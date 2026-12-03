#include "run_lifecycle.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

struct Outcome {
    int exit_code{-1};
    std::string out;
    std::string err;
};

RunOptions simulator_options(const test::TempDir& dir) {
    RunOptions options;
    options.target = BuildTarget::Simulator;
    options.source = dir.path().string();
    options.entry = "main.cpp";
    options.profile = "v1-baseline";
    options.frames = 3;
    return options;
}

// Runs `source` through the shared pipeline against a recording display (no window needed).
Outcome run_source(const std::string& source, test::RecordingRuntime& runtime) {
    test::TempDir dir;
    dir.write("main.cpp", source);
    std::ostringstream out;
    std::ostringstream err;
    Outcome outcome;
    outcome.exit_code = execute_run(simulator_options(dir), runtime, BuildRunner(), out, err);
    outcome.out = out.str();
    outcome.err = err.str();
    return outcome;
}

ApplicationSourcePackage package_for(const test::TempDir& dir, const std::string& source) {
    dir.write("main.cpp", source);
    ApplicationSourcePackage package;
    package.entry_file = "main.cpp";
    package.source_root = dir.path().string();
    package.build_profile = BuildTarget::Simulator;
    return package;
}

const char* kSyntaxError = "#include \"ledart_app.hpp\"\nthis is not C++;\n";
const char* kMissingHeader =
    "#include \"ledart_app.hpp\"\n#include \"no_such_header.hpp\"\n"
    "extern \"C\" void ledart_app_frame(ledart::Canvas&, std::uint64_t) {}\n";
const char* kUndeclaredName =
    "#include \"ledart_app.hpp\"\n"
    "extern \"C\" void ledart_app_frame(ledart::Canvas&, std::uint64_t) { undeclared_name = 3; }\n";
const char* kNoFrameHook = "#include \"ledart_app.hpp\"\nint unrelated = 1;\n";

} // namespace

TEST_CASE("a build failure ends the session as failed with no frames", "[feedback]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, kSyntaxError);
    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    CHECK_FALSE(BuildRunner().run(package, baseline_board_profile(), runtime, sessions, {}));

    const RunSession& session = *sessions.current();
    CHECK(session.status == RunStatus::Failed);
    CHECK(session.ended_at.has_value());
    CHECK(session.frame_summary.frames_rendered == 0);
    CHECK(runtime.starts == 0); // the display is never opened for source that does not compile
    CHECK(runtime.checksums.empty());

    REQUIRE_FALSE(session.diagnostics.empty());
    CHECK(has_errors(session.diagnostics));
    for (const Diagnostic& diagnostic : session.diagnostics) {
        CHECK(diagnostic.phase == "build");
        CHECK(diagnostic.target == "simulator");
        CHECK_THAT(diagnostic.message, ContainsSubstring("main.cpp"));
    }
}

TEST_CASE("every kind of invalid source reports failure and never success", "[feedback]") {
    const std::string source =
        GENERATE(std::string(kSyntaxError), std::string(kMissingHeader),
                 std::string(kUndeclaredName), std::string(kNoFrameHook), std::string());
    test::RecordingRuntime runtime;
    const Outcome outcome = run_source(source, runtime);

    CHECK(outcome.exit_code == kExitFailure);
    CHECK_THAT(outcome.out, ContainsSubstring("failed"));
    CHECK_THAT(outcome.out, !ContainsSubstring("completed"));
    CHECK_THAT(outcome.out, !ContainsSubstring("stopped"));
    CHECK_THAT(outcome.err, ContainsSubstring("error["));
    CHECK(runtime.checksums.empty());
    CHECK(runtime.starts == runtime.stops); // whatever was opened is released
}

TEST_CASE("a missing header is reported with the header name and a fix", "[feedback]") {
    test::RecordingRuntime runtime;
    const Outcome outcome = run_source(kMissingHeader, runtime);

    CHECK_THAT(outcome.err, ContainsSubstring("no_such_header.hpp"));
    CHECK_THAT(outcome.err, ContainsSubstring("hint: Check the #include name"));
}

TEST_CASE("an undeclared name is reported with a fix", "[feedback]") {
    test::RecordingRuntime runtime;
    const Outcome outcome = run_source(kUndeclaredName, runtime);

    CHECK_THAT(outcome.err, ContainsSubstring("undeclared_name"));
    CHECK_THAT(outcome.err, ContainsSubstring("hint: Check the spelling"));
}

TEST_CASE("an application without a frame hook is a run failure that explains the contract",
          "[feedback]") {
    test::RecordingRuntime runtime;
    const Outcome outcome = run_source(kNoFrameHook, runtime);

    CHECK_THAT(outcome.err, ContainsSubstring("error[run] target=simulator"));
    CHECK_THAT(outcome.err, ContainsSubstring("ledart_app_frame"));
    CHECK_THAT(outcome.err, ContainsSubstring("hint:"));
    CHECK(runtime.starts == 0);
}

TEST_CASE("an application that throws fails the run after the frames it rendered", "[feedback]") {
    test::RecordingRuntime runtime;
    const Outcome outcome =
        run_source("#include \"ledart_app.hpp\"\n"
                   "#include <stdexcept>\n"
                   "extern \"C\" void ledart_app_frame(ledart::Canvas&, std::uint64_t frame) {\n"
                   "    if (frame == 1) throw std::runtime_error(\"bad pixel\");\n"
                   "}\n",
                   runtime);

    CHECK(outcome.exit_code == kExitFailure);
    CHECK_THAT(outcome.err, ContainsSubstring("error[run] target=simulator"));
    CHECK_THAT(outcome.err, ContainsSubstring("bad pixel"));
    CHECK_THAT(outcome.out, !ContainsSubstring("completed"));
    CHECK(runtime.checksums.size() == 1);
    CHECK(runtime.stops == 1);
}
