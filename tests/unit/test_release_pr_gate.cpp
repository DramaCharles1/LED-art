#include "release_pr_gate.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using namespace ledart;
using Catch::Matchers::ContainsSubstring;

namespace {

PullRequestQualityGate passing_gate() {
    PullRequestQualityGate gate;
    gate.pr_id = "42";
    gate.required_gates = required_gate_names();
    for (const std::string& name : gate.required_gates) {
        gate.gate_results[name] = GateState::Passing;
    }
    gate.overall_state = GateState::Passing;
    gate.merge_blocked = false;
    return gate;
}

} // namespace

TEST_CASE("five required CI quality gates are defined", "[pr-gate]") {
    const auto& names = required_gate_names();
    REQUIRE(names.size() == 5);
    CHECK(names[0] == "example-validation");
}

TEST_CASE("fully passing gate is valid", "[pr-gate]") {
    CHECK(passing_gate().validate().empty());
}

TEST_CASE("required_gates must include all five gates", "[pr-gate]") {
    PullRequestQualityGate gate = passing_gate();
    gate.required_gates.pop_back();

    const auto diagnostics = gate.validate();
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(
        diagnostics[0].message,
        ContainsSubstring("required_gates MUST include all five required CI quality gates."));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("controller-board-build-test"));
}

TEST_CASE("gate_results must cover every required gate", "[pr-gate]") {
    PullRequestQualityGate gate = passing_gate();
    gate.gate_results.erase("formatting-check");

    const auto diagnostics = gate.validate();
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(diagnostics[0].message,
               ContainsSubstring(
                   "gate_results MUST contain one result for every entry in required_gates."));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("formatting-check"));
}

TEST_CASE("missing or failing overall state requires merge_blocked", "[pr-gate]") {
    PullRequestQualityGate gate = passing_gate();
    gate.merge_blocked = false;

    for (GateState state : {GateState::Missing, GateState::Failing}) {
        gate.overall_state = state;
        const auto diagnostics = gate.validate();
        REQUIRE(diagnostics.size() == 1);
        CHECK_THAT(diagnostics[0].message,
                   ContainsSubstring(
                       "If overall_state is missing or failing, merge_blocked MUST be true."));

        gate.merge_blocked = true;
        CHECK(gate.validate().empty());
        gate.merge_blocked = false;
    }
}

TEST_CASE("passing overall state requires merge_blocked to be false", "[pr-gate]") {
    PullRequestQualityGate gate = passing_gate();
    gate.merge_blocked = true;

    const auto diagnostics = gate.validate();
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(diagnostics[0].message,
               ContainsSubstring("If overall_state is passing, merge_blocked MUST be false."));
}

TEST_CASE("gate state parses and prints", "[pr-gate]") {
    CHECK(parse_gate_state("missing") == GateState::Missing);
    CHECK(parse_gate_state("failing") == GateState::Failing);
    CHECK(parse_gate_state("passing") == GateState::Passing);
    CHECK_FALSE(parse_gate_state("pending").has_value());
    CHECK(std::string(to_string(GateState::Failing)) == "failing");
}
