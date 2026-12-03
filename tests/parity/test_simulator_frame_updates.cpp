#include "build_runner.hpp"
#include "test_support.hpp"

#ifdef LEDART_HAS_SIMULATOR
#include "simulator_runtime.hpp"
#endif

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <string>
#include <vector>

using namespace ledart;

namespace {

ApplicationSourcePackage example_package(const std::string& name) {
    ApplicationSourcePackage package;
    package.entry_file = "main.cpp";
    package.source_root = std::string(LEDART_EXAMPLES_DIR) + "/" + name;
    package.build_profile = BuildTarget::Simulator;
    return package;
}

PipelineOptions frames(std::uint64_t count) {
    PipelineOptions options;
    options.max_frames = count;
    options.frame_interval = std::chrono::milliseconds(0);
    return options;
}

} // namespace

TEST_CASE("example frames update sequentially", "[parity][simulator]") {
    const std::string example = GENERATE(as<std::string>{}, "example1", "example2");
    CAPTURE(example);
    constexpr std::uint64_t kFrames = 12;

    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);
    const BuildRunner runner;
    REQUIRE(runner.run(example_package(example), baseline_board_profile(), runtime, sessions,
                       frames(kFrames)));

    CHECK(sessions.current()->status == RunStatus::Completed);
    REQUIRE(runtime.checksums.size() == kFrames);
    CHECK(runtime.width == baseline_board_profile().width_px);
    CHECK(runtime.height == baseline_board_profile().height_px);

    // Each presented frame must differ from the one before it: the visible output advances.
    for (std::size_t i = 1; i < runtime.checksums.size(); ++i) {
        CAPTURE(i);
        CHECK(runtime.checksums[i] != runtime.checksums[i - 1]);
    }
    // The animation also travels: the first and last frames differ.
    CHECK(runtime.checksums.front() != runtime.checksums.back());
}

TEST_CASE("example output is deterministic across runs", "[parity][simulator]") {
    const BuildRunner runner;
    std::vector<std::uint64_t> first;
    for (int attempt = 0; attempt < 2; ++attempt) {
        test::RecordingRuntime runtime;
        RunSessionManager sessions;
        sessions.begin(BuildTarget::Simulator);
        REQUIRE(runner.run(example_package("example2"), baseline_board_profile(), runtime, sessions,
                           frames(6)));
        if (attempt == 0) {
            first = runtime.checksums;
        } else {
            CHECK(runtime.checksums == first);
        }
    }
}

#ifdef LEDART_HAS_SIMULATOR

TEST_CASE("simulator window receives every frame", "[parity][simulator]") {
    test::use_headless_display();

    SimulatorRuntime simulator;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);
    const BuildRunner runner;
    REQUIRE(runner.run(example_package("example1"), baseline_board_profile(), simulator, sessions,
                       frames(8)));

    CHECK(sessions.current()->status == RunStatus::Completed);
    CHECK(sessions.current()->frame_summary.frames_rendered == 8);
    CHECK(simulator.frames_presented() == 8);
}

#endif
