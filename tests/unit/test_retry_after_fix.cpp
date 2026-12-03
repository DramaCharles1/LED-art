#include "run_lifecycle.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

const char* kBrokenSource = "#include \"ledart_app.hpp\"\nthis is not C++;\n";

RunOptions options_for(const test::TempDir& dir) {
    RunOptions options;
    options.target = BuildTarget::Simulator;
    options.source = dir.path().string();
    options.entry = "main.cpp";
    options.profile = "v1-baseline";
    options.frames = 3;
    return options;
}

PipelineOptions fast_options(std::uint64_t frames) {
    PipelineOptions options;
    options.max_frames = frames;
    options.frame_interval = std::chrono::milliseconds(0);
    return options;
}

} // namespace

TEST_CASE("fixing the source and running again succeeds", "[retry]") {
    test::TempDir dir;
    dir.write("main.cpp", kBrokenSource);
    test::RecordingRuntime runtime;

    std::ostringstream first_out;
    std::ostringstream first_err;
    CHECK(execute_run(options_for(dir), runtime, BuildRunner(), first_out, first_err) ==
          kExitFailure);
    CHECK_THAT(first_out.str(), ContainsSubstring("failed"));
    CHECK_FALSE(first_err.str().empty());

    dir.write("main.cpp", test::kCounterApp);
    std::ostringstream second_out;
    std::ostringstream second_err;
    CHECK(execute_run(options_for(dir), runtime, BuildRunner(), second_out, second_err) == kExitOk);
    CHECK_THAT(second_out.str(), ContainsSubstring("completed after 3 frames on simulator"));
    CHECK(second_err.str().empty()); // no leftover errors from the failed attempt
    CHECK(runtime.checksums.size() == 3);
}

TEST_CASE("fixing a missing frame hook allows the next run", "[retry]") {
    test::TempDir dir;
    dir.write("main.cpp", "#include \"ledart_app.hpp\"\nint unrelated = 1;\n");
    test::RecordingRuntime runtime;
    std::ostringstream out;
    std::ostringstream err;
    REQUIRE(execute_run(options_for(dir), runtime, BuildRunner(), out, err) == kExitFailure);

    dir.write("main.cpp", test::kCounterApp);
    std::ostringstream retry_out;
    std::ostringstream retry_err;
    CHECK(execute_run(options_for(dir), runtime, BuildRunner(), retry_out, retry_err) == kExitOk);
    CHECK(retry_err.str().empty());
}

TEST_CASE("a rerun after a failed build gets a fresh session and clean diagnostics", "[retry]") {
    test::TempDir dir;
    dir.write("main.cpp", kBrokenSource);
    ApplicationSourcePackage package;
    package.entry_file = "main.cpp";
    package.source_root = dir.path().string();
    package.build_profile = BuildTarget::Simulator;

    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    const BuildRunner runner;

    sessions.begin(BuildTarget::Simulator);
    REQUIRE_FALSE(
        runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(2)));
    const std::string failed_id = sessions.current()->run_id;
    REQUIRE_FALSE(sessions.current()->diagnostics.empty());

    dir.write("main.cpp", test::kCounterApp);
    REQUIRE(sessions.rerun() != nullptr);
    CHECK(runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(2)));

    const RunSession& retried = *sessions.current();
    CHECK(retried.run_id != failed_id);
    CHECK(retried.status == RunStatus::Completed);
    CHECK(retried.diagnostics.empty());
    CHECK(retried.frame_summary.frames_rendered == 2);

    REQUIRE(sessions.history().size() == 2);
    CHECK(sessions.history().front().status == RunStatus::Failed);
    CHECK_FALSE(sessions.history().front().diagnostics.empty()); // the failure stays on record
}

TEST_CASE("repeated failures do not leave the pipeline unusable", "[retry]") {
    test::TempDir dir;
    test::RecordingRuntime runtime;

    for (int attempt = 0; attempt < 3; ++attempt) {
        dir.write("main.cpp", kBrokenSource);
        std::ostringstream out;
        std::ostringstream err;
        CHECK(execute_run(options_for(dir), runtime, BuildRunner(), out, err) == kExitFailure);
    }

    dir.write("main.cpp", test::kCounterApp);
    std::ostringstream out;
    std::ostringstream err;
    CHECK(execute_run(options_for(dir), runtime, BuildRunner(), out, err) == kExitOk);
    CHECK(runtime.starts == 1);
    CHECK(runtime.stops == 1);
}
