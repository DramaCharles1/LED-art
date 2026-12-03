#include "command_dispatch.hpp"
#include "run_hardware_command.hpp"
#include "run_lifecycle.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

RunOptions hardware_options(const test::TempDir& dir, std::uint64_t frames = 0) {
    RunOptions options;
    options.target = BuildTarget::HardwareBaseline;
    options.source = dir.path().string();
    options.entry = "main.cpp";
    options.profile = "v1-baseline";
    options.frames = frames;
    return options;
}

std::vector<std::string> hardware_args(const test::TempDir& dir,
                                       std::vector<std::string> extra = {}) {
    std::vector<std::string> args{"run",      "--target",          "hardware-baseline",
                                  "--source", dir.path().string(), "--entry",
                                  "main.cpp", "--profile",         "v1-baseline"};
    args.insert(args.end(), extra.begin(), extra.end());
    return args;
}

} // namespace

TEST_CASE("run --target hardware-baseline reaches the run handler with the contract options",
          "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp");

    RunOptions seen;
    int calls = 0;
    CommandHandlers handlers = default_handlers();
    handlers.run = [&](const RunOptions& options, std::ostream&, std::ostream&) {
        seen = options;
        ++calls;
        return kExitOk;
    };

    std::ostringstream out;
    std::ostringstream err;
    CHECK(dispatch(hardware_args(dir), out, err, handlers) == kExitOk);
    REQUIRE(calls == 1);
    CHECK(seen.target == BuildTarget::HardwareBaseline);
    CHECK(seen.source == dir.path().string());
    CHECK(seen.entry == "main.cpp");
    CHECK(seen.profile == "v1-baseline");
    CHECK(seen.frames == 0);
}

TEST_CASE("hardware run builds the source and presents frames through the driver",
          "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    test::RecordingHub75Driver driver;
    std::ostringstream out;
    std::ostringstream err;
    CHECK(run_hardware_command(hardware_options(dir, 4), driver, out, err) == kExitOk);

    CHECK_THAT(out.str(), ContainsSubstring("building 'main.cpp' for hardware-baseline"));
    CHECK_THAT(out.str(), ContainsSubstring("completed after 4 frames on hardware-baseline"));
    CHECK(err.str().empty());

    CHECK(driver.begins == 1);
    CHECK(driver.ends == 1);
    CHECK(driver.checksums.size() == 4);
    CHECK(driver.begun_profile.profile_id == "v1-baseline");
    CHECK(driver.width ==
          baseline_board_profile().width_px * baseline_board_profile().chain_length);
    CHECK(driver.height == baseline_board_profile().height_px);
}

TEST_CASE("hardware run reuses the simulator application code unchanged", "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    // The same entry file drives both runtimes; the frames each presents must be identical.
    test::RecordingRuntime simulator_double;
    test::RecordingHub75Driver driver;
    {
        std::ostringstream out;
        std::ostringstream err;
        RunOptions options = hardware_options(dir, 5);
        options.target = BuildTarget::Simulator;
        REQUIRE(execute_run(options, simulator_double, BuildRunner(), out, err) == kExitOk);
    }
    {
        std::ostringstream out;
        std::ostringstream err;
        REQUIRE(run_hardware_command(hardware_options(dir, 5), driver, out, err) == kExitOk);
    }
    CHECK(driver.checksums == simulator_double.checksums);
}

TEST_CASE("hardware run reports a build failure without touching the panel", "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp", "#include \"ledart_app.hpp\"\nthis is not C++;\n");

    test::RecordingHub75Driver driver;
    std::ostringstream out;
    std::ostringstream err;
    CHECK(run_hardware_command(hardware_options(dir, 3), driver, out, err) == kExitFailure);

    CHECK_THAT(err.str(), ContainsSubstring("error[build] target=hardware-baseline"));
    CHECK_THAT(out.str(), ContainsSubstring("failed"));
    CHECK_THAT(out.str(), !ContainsSubstring("completed"));
    CHECK(driver.begins == 0);
    CHECK(driver.checksums.empty());
}

TEST_CASE("hardware run reports a panel startup failure with target context", "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    test::RecordingHub75Driver driver;
    driver.fail_begin = true;
    std::ostringstream out;
    std::ostringstream err;
    CHECK(run_hardware_command(hardware_options(dir, 3), driver, out, err) == kExitFailure);

    CHECK_THAT(err.str(), ContainsSubstring("error[run] target=hardware-baseline"));
    CHECK_THAT(err.str(), ContainsSubstring("panel not responding"));
    CHECK(driver.checksums.empty());
}

TEST_CASE("default hardware run explains that the host has no controller link", "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    std::ostringstream out;
    std::ostringstream err;
    const int code = dispatch(hardware_args(dir, {"--frames", "3"}), out, err, default_handlers());
    CHECK(code == kExitFailure);
    CHECK_THAT(err.str(), ContainsSubstring("error[run] target=hardware-baseline"));
    CHECK_THAT(err.str(), ContainsSubstring("baseline-deployment.md"));
    CHECK_THAT(out.str(), !ContainsSubstring("completed"));
}

TEST_CASE("hardware run rejects invalid input before building", "[cli][hardware]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    std::ostringstream out;
    std::ostringstream err;
    const int code =
        dispatch({"run", "--target", "hardware-baseline", "--source", dir.path().string() + "/nope",
                  "--entry", "main.cpp", "--profile", "v1-baseline"},
                 out, err, default_handlers());
    CHECK(code == kExitFailure);
    CHECK_THAT(err.str(), ContainsSubstring("target=hardware-baseline"));
    CHECK(out.str().empty());
}
