#include "command_dispatch.hpp"
#include "error_translator.hpp"
#include "run_lifecycle.hpp"
#include "run_output_formatter.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

std::vector<std::string> split_lines(const std::string& text) {
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }
    return lines;
}

bool is_hint_line(const std::string& line) {
    return line.rfind("  hint: ", 0) == 0;
}

} // namespace

TEST_CASE("run failure output names phase, target, and reason on every error line",
          "[cli][stderr]") {
    test::TempDir dir;
    dir.write("main.cpp", "#include \"ledart_app.hpp\"\nthis is not C++;\n");
    RunOptions options;
    options.source = dir.path().string();
    options.entry = "main.cpp";
    options.profile = "v1-baseline";
    options.frames = 2;

    test::RecordingRuntime runtime;
    std::ostringstream out;
    std::ostringstream err;
    REQUIRE(execute_run(options, runtime, BuildRunner(), out, err) == kExitFailure);

    const std::vector<std::string> lines = split_lines(err.str());
    REQUIRE_FALSE(lines.empty());
    bool saw_hint = false;
    for (const std::string& line : lines) {
        if (is_hint_line(line)) {
            saw_hint = true;
            CHECK(line.size() > std::string("  hint: ").size());
            continue;
        }
        CHECK_THAT(line, ContainsSubstring("error[build] target=simulator: "));
        CHECK(line.size() > std::string("error[build] target=simulator: ").size());
    }
    CHECK(saw_hint);
    CHECK_THAT(err.str(), ContainsSubstring("main.cpp"));
}

TEST_CASE("run-phase failures are labeled run with the target", "[cli][stderr]") {
    test::TempDir dir;
    dir.write("main.cpp", "#include \"ledart_app.hpp\"\nint unrelated = 1;\n");
    RunOptions options;
    options.target = BuildTarget::HardwareBaseline;
    options.source = dir.path().string();
    options.entry = "main.cpp";
    options.profile = "v1-baseline";

    test::RecordingRuntime runtime;
    std::ostringstream out;
    std::ostringstream err;
    REQUIRE(execute_run(options, runtime, BuildRunner(), out, err) == kExitFailure);
    CHECK_THAT(err.str(), ContainsSubstring("error[run] target=hardware-baseline: "));
}

TEST_CASE("validation failures from the dispatcher carry phase and target for both targets",
          "[cli][stderr]") {
    test::TempDir dir;

    for (const char* target : {"simulator", "hardware-baseline"}) {
        std::ostringstream out;
        std::ostringstream err;
        const int code = dispatch({"run", "--target", target, "--source", dir.path().string(),
                                   "--entry", "missing.cpp", "--profile", "v1-baseline"},
                                  out, err, default_handlers());
        CHECK(code == kExitFailure);
        CHECK(out.str().empty());
        CHECK_THAT(err.str(), ContainsSubstring(std::string("error[validation] target=") + target +
                                                ": entry_file MUST exist under source_root."));
        CHECK_THAT(err.str(), ContainsSubstring("missing.cpp"));
    }
}

TEST_CASE("a profile mismatch names the target and the rejected profile", "[cli][stderr]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    std::ostringstream out;
    std::ostringstream err;
    const int code = dispatch({"run", "--target", "simulator", "--source", dir.path().string(),
                               "--entry", "main.cpp", "--profile", "v2"},
                              out, err, default_handlers());
    CHECK(code == kExitFailure);
    CHECK_THAT(err.str(), ContainsSubstring("target=simulator"));
    CHECK_THAT(err.str(), ContainsSubstring("v2"));
}

TEST_CASE("format_run_failure never ends silently", "[cli][stderr]") {
    const std::string text = format_run_failure({}, "simulator");
    CHECK_THAT(text, ContainsSubstring("error[run] target=simulator: "));

    const std::string warnings_only = format_run_failure(
        {Diagnostic{Severity::Warning, "build", "simulator", "unused variable"}}, "simulator");
    CHECK_THAT(warnings_only,
               ContainsSubstring("warning[build] target=simulator: unused variable"));
    CHECK_THAT(warnings_only, ContainsSubstring("error[run] target=simulator: "));
}

TEST_CASE("format_run_failure fills in a missing target and phase", "[cli][stderr]") {
    Diagnostic diagnostic;
    diagnostic.message = "something went wrong";

    const std::string text = format_run_failure({diagnostic}, "hardware-baseline");
    CHECK_THAT(text,
               ContainsSubstring("error[run] target=hardware-baseline: something went wrong"));
}

TEST_CASE("translation keeps the original message and adds a hint", "[cli][stderr]") {
    const Diagnostic raw =
        make_error("build",
                   "Compilation of 'main.cpp' failed: main.cpp:3:1: fatal error: x.hpp: No such "
                   "file or directory",
                   "simulator");

    const TranslatedDiagnostic translated = translate_diagnostic(raw);
    CHECK(translated.diagnostic.message == raw.message);
    CHECK(translated.diagnostic.phase == "build");
    CHECK(translated.diagnostic.target == "simulator");
    CHECK_THAT(translated.hint, ContainsSubstring("#include"));
}

TEST_CASE("translation recognizes common failures", "[cli][stderr]") {
    struct Case {
        const char* phase;
        const char* message;
        const char* hint_fragment;
    };
    const Case cases[] = {
        {"build", "main.cpp:5:3: error: 'x' was not declared in this scope", "spelling"},
        {"build", "main.cpp:5:3: error: use of undeclared identifier 'x'", "spelling"},
        {"build", "main.cpp:5:3: error: expected ';' before '}' token", "missing ';'"},
        {"build", "main.cpp:5:3: error: invalid conversion", "Fix the first error"},
        {"run", "Cannot load the compiled application: undefined symbol: foo", "not available"},
        {"run", "The application frame hook threw on frame 2: boom", "exception"},
        {"run", "The application does not define 'ledart_app_frame'.", "frame hook"},
    };
    for (const Case& c : cases) {
        CAPTURE(c.message);
        const TranslatedDiagnostic translated =
            translate_diagnostic(make_error(c.phase, c.message));
        CHECK_THAT(translated.hint, ContainsSubstring(c.hint_fragment));
    }
}

TEST_CASE("translation gives no hint for non-errors or already actionable messages",
          "[cli][stderr]") {
    CHECK(translate_diagnostic(Diagnostic{Severity::Warning, "build", "", "unused"}).hint.empty());
    CHECK(translate_diagnostic(
              make_error("build", "Cannot start the C++ compiler 'c++': no such file. Set CXX."))
              .hint.empty());
    CHECK(translate_diagnostic(make_error("validation", "Unknown profile 'v2'.")).hint.empty());
}

TEST_CASE("translate_diagnostics preserves order and applies the default target", "[cli][stderr]") {
    const auto translated = translate_diagnostics(
        {make_error("build", "first"), make_error("build", "second", "hardware-baseline")},
        "simulator");
    REQUIRE(translated.size() == 2);
    CHECK(translated[0].diagnostic.message == "first");
    CHECK(translated[0].diagnostic.target == "simulator");
    CHECK(translated[1].diagnostic.target == "hardware-baseline");
}
