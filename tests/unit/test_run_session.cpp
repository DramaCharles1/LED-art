#include "run_session.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using namespace ledart;
using Catch::Matchers::ContainsSubstring;

namespace {
const auto kNow = std::chrono::system_clock::time_point{} + std::chrono::hours(1);
}

TEST_CASE("run session follows the allowed state transitions", "[run-session]") {
    RunSession session;
    REQUIRE(session.status == RunStatus::Created);

    CHECK_FALSE(session.transition(RunStatus::Running, kNow)); // must build first
    CHECK(session.status == RunStatus::Created);

    CHECK(session.transition(RunStatus::Building, kNow));
    CHECK(session.transition(RunStatus::Running, kNow));
    CHECK_FALSE(session.ended_at.has_value());
    CHECK(session.transition(RunStatus::Completed, kNow));
    CHECK(session.ended_at == kNow);
}

TEST_CASE("terminal states set ended_at and accept no further transitions", "[run-session]") {
    SECTION("building -> failed") {
        RunSession session;
        session.transition(RunStatus::Building, kNow);
        CHECK(session.transition(RunStatus::Failed, kNow));
        CHECK(session.ended_at.has_value());
    }
    SECTION("running -> stopped") {
        RunSession session;
        session.transition(RunStatus::Building, kNow);
        session.transition(RunStatus::Running, kNow);
        CHECK(session.transition(RunStatus::Stopped, kNow));
        CHECK(session.ended_at.has_value());
        CHECK_FALSE(session.transition(RunStatus::Running, kNow));
        CHECK_FALSE(session.transition(RunStatus::Building, kNow));
    }
    SECTION("building cannot complete directly") {
        RunSession session;
        session.transition(RunStatus::Building, kNow);
        CHECK_FALSE(session.transition(RunStatus::Completed, kNow));
        CHECK_FALSE(session.ended_at.has_value());
    }
}

TEST_CASE("target must align with the selected build profile", "[run-session]") {
    RunSession session;
    session.target = BuildTarget::Simulator;

    CHECK(session.validate(BuildTarget::Simulator).empty());

    const auto diagnostics = session.validate(BuildTarget::HardwareBaseline);
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(diagnostics[0].message,
               ContainsSubstring("target MUST align with selected build_profile."));
}

TEST_CASE("terminal status without ended_at is invalid", "[run-session]") {
    RunSession session;
    session.status = RunStatus::Completed;

    const auto diagnostics = session.validate(BuildTarget::Simulator);
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(
        diagnostics[0].message,
        ContainsSubstring("ended_at MUST be set when status transitions to terminal state."));

    session.ended_at = kNow;
    CHECK(session.validate(BuildTarget::Simulator).empty());
}

TEST_CASE("non-terminal status does not require ended_at", "[run-session]") {
    RunSession session;
    session.status = RunStatus::Running;
    CHECK(session.validate(BuildTarget::Simulator).empty());
}
