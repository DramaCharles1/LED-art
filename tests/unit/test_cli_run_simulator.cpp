#include "command_dispatch.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

struct Result {
    int exit_code{-1};
    std::string out;
    std::string err;
};

std::vector<std::string> run_args(const test::TempDir& dir, std::vector<std::string> extra = {}) {
    std::vector<std::string> args{"run",      "--target",          "simulator",
                                  "--source", dir.path().string(), "--entry",
                                  "main.cpp", "--profile",         "v1-baseline"};
    args.insert(args.end(), extra.begin(), extra.end());
    return args;
}

Result invoke_default(const std::vector<std::string>& args) {
    test::use_headless_display();
    std::ostringstream out;
    std::ostringstream err;
    Result result;
    result.exit_code = dispatch(args, out, err, default_handlers());
    result.out = out.str();
    result.err = err.str();
    return result;
}

} // namespace

TEST_CASE("run --frames is optional and must be a positive integer", "[cli][simulator]") {
    test::TempDir dir;
    dir.write("main.cpp");

    RunOptions seen;
    CommandHandlers handlers = default_handlers();
    handlers.run = [&seen](const RunOptions& options, std::ostream&, std::ostream&) {
        seen = options;
        return kExitOk;
    };
    auto invoke = [&](const std::vector<std::string>& args) {
        std::ostringstream out;
        std::ostringstream err;
        return dispatch(args, out, err, handlers);
    };

    CHECK(invoke(run_args(dir)) == kExitOk);
    CHECK(seen.frames == 0);

    CHECK(invoke(run_args(dir, {"--frames", "12"})) == kExitOk);
    CHECK(seen.frames == 12);

    for (const char* bad : {"0", "-3", "abc", "5x", ""}) {
        CHECK(invoke(run_args(dir, {"--frames", bad})) == kExitUsage);
    }
}

#ifdef LEDART_HAS_SIMULATOR

TEST_CASE("run --target simulator builds and runs the source", "[cli][simulator]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    const Result result = invoke_default(run_args(dir, {"--frames", "3"}));
    CHECK(result.exit_code == kExitOk);
    CHECK_THAT(result.out, ContainsSubstring("building 'main.cpp' for simulator"));
    CHECK_THAT(result.out, ContainsSubstring("completed after 3 frames on simulator"));
    CHECK(result.err.empty());
}

TEST_CASE("run reports a build failure with phase and target", "[cli][simulator]") {
    test::TempDir dir;
    dir.write("main.cpp", "#include \"ledart_app.hpp\"\nthis is not C++;\n");

    const Result result = invoke_default(run_args(dir, {"--frames", "3"}));
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("error[build] target=simulator"));
    CHECK_THAT(result.err, ContainsSubstring("main.cpp"));
    CHECK_THAT(result.out, ContainsSubstring("failed"));
    CHECK_THAT(result.out, !ContainsSubstring("completed"));
}

TEST_CASE("run reports an application without a frame hook", "[cli][simulator]") {
    test::TempDir dir;
    dir.write("main.cpp", "#include \"ledart_app.hpp\"\nint unrelated = 1;\n");

    const Result result = invoke_default(run_args(dir, {"--frames", "3"}));
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("error[run] target=simulator"));
    CHECK_THAT(result.err, ContainsSubstring("ledart_app_frame"));
}

#endif

TEST_CASE("run rejects a non-baseline profile before building", "[cli][simulator]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    std::vector<std::string> args = run_args(dir);
    args.back() = "v2";
    const Result result = invoke_default(args);
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("target=simulator"));
    CHECK(result.out.empty());
}

TEST_CASE("run for hardware-baseline is not handled by the simulator command", "[cli]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    std::vector<std::string> args = run_args(dir, {"--frames", "2"});
    args[2] = "hardware-baseline";
    const Result result = invoke_default(args);
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("target=hardware-baseline"));
    CHECK_THAT(result.err, !ContainsSubstring("target=simulator"));
}
