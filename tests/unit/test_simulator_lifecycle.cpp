#include "build_runner.hpp"
#include "run_session_manager.hpp"
#include "test_support.hpp"

#ifdef LEDART_HAS_SIMULATOR
#include "simulator_runtime.hpp"
#endif

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <set>

using namespace ledart;
using Catch::Matchers::ContainsSubstring;

namespace {

ApplicationSourcePackage package_for(const test::TempDir& dir, const std::string& source) {
    dir.write("main.cpp", source);
    ApplicationSourcePackage package;
    package.entry_file = "main.cpp";
    package.source_root = dir.path().string();
    package.build_profile = BuildTarget::Simulator;
    return package;
}

PipelineOptions fast_options(std::uint64_t frames) {
    PipelineOptions options;
    options.max_frames = frames;
    options.frame_interval = std::chrono::milliseconds(0);
    return options;
}

} // namespace

TEST_CASE("session manager allows one active run at a time", "[lifecycle]") {
    RunSessionManager sessions;
    CHECK(sessions.current() == nullptr);
    CHECK_FALSE(sessions.active());

    const RunSession* first = sessions.begin(BuildTarget::Simulator);
    REQUIRE(first != nullptr);
    CHECK(first->status == RunStatus::Created);
    CHECK(sessions.active());
    CHECK(sessions.begin(BuildTarget::Simulator) == nullptr);
    CHECK(sessions.rerun() == nullptr);
}

TEST_CASE("session manager applies only valid transitions", "[lifecycle]") {
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    CHECK_FALSE(sessions.advance(RunStatus::Running)); // must build first
    CHECK_FALSE(sessions.stop());                      // not running yet
    CHECK(sessions.advance(RunStatus::Building));
    CHECK(sessions.advance(RunStatus::Running));

    sessions.record_frame();
    sessions.record_frame();
    CHECK(sessions.current()->frame_summary.frames_rendered == 2);

    CHECK(sessions.stop());
    CHECK(sessions.current()->status == RunStatus::Stopped);
    CHECK(sessions.current()->ended_at.has_value());
    CHECK(sessions.current()->validate(BuildTarget::Simulator).empty());
    CHECK_FALSE(sessions.active());
    CHECK_FALSE(sessions.advance(RunStatus::Running)); // terminal states do not reopen
}

TEST_CASE("session manager records failures and completion", "[lifecycle]") {
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);
    CHECK_FALSE(sessions.fail(make_error("build", "too early"))); // created cannot fail
    sessions.advance(RunStatus::Building);
    REQUIRE(sessions.fail(make_error("build", "syntax error", "simulator")));
    CHECK(sessions.current()->status == RunStatus::Failed);
    CHECK(sessions.current()->diagnostics.size() == 1);
    CHECK(sessions.current()->ended_at.has_value());

    sessions.rerun();
    sessions.advance(RunStatus::Building);
    sessions.advance(RunStatus::Running);
    CHECK(sessions.complete());
    CHECK(sessions.current()->status == RunStatus::Completed);
}

TEST_CASE("rerun starts a fresh session for the same target", "[lifecycle]") {
    RunSessionManager sessions;
    CHECK(sessions.rerun() == nullptr); // nothing to rerun yet

    sessions.begin(BuildTarget::HardwareBaseline);
    const std::string first_id = sessions.current()->run_id;
    sessions.advance(RunStatus::Building);
    sessions.fail(make_error("build", "broken"));

    const RunSession* second = sessions.rerun();
    REQUIRE(second != nullptr);
    CHECK(second->target == BuildTarget::HardwareBaseline);
    CHECK(second->status == RunStatus::Created);
    CHECK(second->diagnostics.empty());
    CHECK(second->run_id != first_id);
    CHECK(sessions.history().size() == 2);
    CHECK(sessions.history().front().status == RunStatus::Failed);
}

TEST_CASE("run ids are unique", "[lifecycle]") {
    RunSessionManager sessions;
    std::set<std::string> ids;
    for (int i = 0; i < 5; ++i) {
        const RunSession* session = sessions.begin(BuildTarget::Simulator);
        REQUIRE(session != nullptr);
        ids.insert(session->run_id);
        sessions.advance(RunStatus::Building);
        sessions.fail(make_error("build", "x"));
    }
    CHECK(ids.size() == 5);
}

TEST_CASE("pipeline completes a bounded run and releases the display", "[lifecycle]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, test::kCounterApp);
    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    const BuildRunner runner;
    CHECK(runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(4)));

    const RunSession& session = *sessions.current();
    CHECK(session.status == RunStatus::Completed);
    CHECK(session.frame_summary.frames_rendered == 4);
    CHECK(session.ended_at.has_value());
    CHECK(session.diagnostics.empty());
    CHECK(runtime.starts == 1);
    CHECK(runtime.stops == 1);
    CHECK(runtime.width == baseline_board_profile().width_px);
    CHECK(runtime.height == baseline_board_profile().height_px);
}

TEST_CASE("pipeline stops when a stop is requested", "[lifecycle]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, test::kCounterApp);
    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    int polls = 0;
    PipelineOptions options = fast_options(0);
    options.stop_requested = [&polls] { return ++polls > 3; };

    const BuildRunner runner;
    CHECK(runner.run(package, baseline_board_profile(), runtime, sessions, options));
    CHECK(sessions.current()->status == RunStatus::Stopped);
    CHECK(sessions.current()->frame_summary.frames_rendered == 3);
    CHECK(runtime.stops == 1);
}

TEST_CASE("pipeline stops when the display is closed", "[lifecycle]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, test::kCounterApp);
    test::RecordingRuntime runtime;
    runtime.quit_after = 2;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    const BuildRunner runner;
    CHECK(runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(0)));
    CHECK(sessions.current()->status == RunStatus::Stopped);
    CHECK(sessions.current()->frame_summary.frames_rendered == 2);
}

TEST_CASE("the same runtime can run again after a stop", "[lifecycle]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, test::kCounterApp);
    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    const BuildRunner runner;

    sessions.begin(BuildTarget::Simulator);
    runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(2));
    const std::string first_id = sessions.current()->run_id;

    REQUIRE(sessions.rerun() != nullptr);
    runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(3));

    CHECK(sessions.current()->run_id != first_id);
    CHECK(sessions.current()->status == RunStatus::Completed);
    CHECK(sessions.current()->frame_summary.frames_rendered == 3);
    CHECK(sessions.history().front().frame_summary.frames_rendered == 2);
    CHECK(runtime.starts == 2);
    CHECK(runtime.stops == 2);
}

TEST_CASE("pipeline fails the run when the display cannot start", "[lifecycle]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, test::kCounterApp);
    test::RecordingRuntime runtime;
    runtime.fail_start = true;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    const BuildRunner runner;
    CHECK_FALSE(runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(2)));
    CHECK(sessions.current()->status == RunStatus::Failed);
    CHECK(sessions.current()->frame_summary.frames_rendered == 0);
    REQUIRE_FALSE(sessions.current()->diagnostics.empty());
    CHECK(sessions.current()->diagnostics.front().target == "simulator");
    CHECK(runtime.stops == 0); // never started, so nothing to release
}

TEST_CASE("pipeline fails the run when the application throws", "[lifecycle]") {
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(
        dir, "#include \"ledart_app.hpp\"\n"
             "#include <stdexcept>\n"
             "extern \"C\" void ledart_app_frame(ledart::Canvas&, std::uint64_t frame) {\n"
             "    if (frame == 2) throw std::runtime_error(\"boom\");\n"
             "}\n");
    test::RecordingRuntime runtime;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    const BuildRunner runner;
    CHECK_FALSE(runner.run(package, baseline_board_profile(), runtime, sessions, fast_options(10)));
    CHECK(sessions.current()->status == RunStatus::Failed);
    CHECK(sessions.current()->frame_summary.frames_rendered == 2);
    REQUIRE_FALSE(sessions.current()->diagnostics.empty());
    CHECK_THAT(sessions.current()->diagnostics.back().message, ContainsSubstring("boom"));
    CHECK(runtime.stops == 1);
}

#ifdef LEDART_HAS_SIMULATOR

TEST_CASE("simulator runtime starts, stops, and starts again", "[lifecycle][simulator]") {
    test::use_headless_display();
    SimulatorRuntime simulator;
    Canvas canvas(64, 32);
    std::vector<Diagnostic> diagnostics;

    CHECK_FALSE(simulator.running());
    CHECK(simulator.present(canvas) == PresentResult::QuitRequested); // not started

    REQUIRE(simulator.start(baseline_board_profile(), diagnostics));
    CHECK(simulator.running());
    CHECK(simulator.present(canvas) == PresentResult::Continue);
    CHECK(simulator.present(canvas) == PresentResult::Continue);
    CHECK(simulator.frames_presented() == 2);

    simulator.stop();
    CHECK_FALSE(simulator.running());
    simulator.stop(); // idempotent

    REQUIRE(simulator.start(baseline_board_profile(), diagnostics));
    CHECK(simulator.frames_presented() == 0); // counters reset on rerun
    CHECK(simulator.present(canvas) == PresentResult::Continue);
    CHECK(diagnostics.empty());
}

TEST_CASE("pipeline drives the simulator runtime", "[lifecycle][simulator]") {
    test::use_headless_display();
    test::TempDir dir;
    const ApplicationSourcePackage package = package_for(dir, test::kCounterApp);
    SimulatorRuntime simulator;
    RunSessionManager sessions;
    sessions.begin(BuildTarget::Simulator);

    const BuildRunner runner;
    CHECK(runner.run(package, baseline_board_profile(), simulator, sessions, fast_options(5)));
    CHECK(sessions.current()->status == RunStatus::Completed);
    CHECK(simulator.frames_presented() == 5);
    CHECK_FALSE(simulator.running()); // released when the run ended
}

#endif
