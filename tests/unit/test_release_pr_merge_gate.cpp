#include "release_pr_gate_evaluator.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using namespace ledart;
using Catch::Matchers::ContainsSubstring;

namespace {

std::map<std::string, GateState> all_gates(GateState state) {
    std::map<std::string, GateState> reported;
    for (const std::string& name : required_gate_names()) {
        reported[name] = state;
    }
    return reported;
}

} // namespace

TEST_CASE("all five gates passing makes the pull request merge-eligible", "[pr-merge-gate]") {
    const PullRequestQualityGate gate =
        evaluate_release_pr_gate("42", all_gates(GateState::Passing));

    CHECK(gate.pr_id == "42");
    CHECK(gate.required_gates == required_gate_names());
    CHECK(gate.overall_state == GateState::Passing);
    CHECK_FALSE(gate.merge_blocked);
    CHECK(gate.validate().empty());
}

TEST_CASE("a pull request with no reported gates is blocked as missing", "[pr-merge-gate]") {
    const PullRequestQualityGate gate = evaluate_release_pr_gate("7", {});

    CHECK(gate.overall_state == GateState::Missing);
    CHECK(gate.merge_blocked);
    REQUIRE(gate.gate_results.size() == required_gate_names().size());
    for (const auto& [name, state] : gate.gate_results) {
        CAPTURE(name);
        CHECK(state == GateState::Missing);
    }
    CHECK(gate.validate().empty());
}

TEST_CASE("any single missing gate blocks the merge", "[pr-merge-gate]") {
    for (const std::string& missing : required_gate_names()) {
        CAPTURE(missing);
        std::map<std::string, GateState> reported = all_gates(GateState::Passing);
        reported.erase(missing);

        const PullRequestQualityGate gate = evaluate_release_pr_gate("1", reported);
        CHECK(gate.gate_results.at(missing) == GateState::Missing);
        CHECK(gate.overall_state == GateState::Missing);
        CHECK(gate.merge_blocked);
    }
}

TEST_CASE("any single failing gate blocks the merge", "[pr-merge-gate]") {
    for (const std::string& failing : required_gate_names()) {
        CAPTURE(failing);
        std::map<std::string, GateState> reported = all_gates(GateState::Passing);
        reported[failing] = GateState::Failing;

        const PullRequestQualityGate gate = evaluate_release_pr_gate("1", reported);
        CHECK(gate.gate_results.at(failing) == GateState::Failing);
        CHECK(gate.overall_state == GateState::Failing);
        CHECK(gate.merge_blocked);
    }
}

TEST_CASE("failing takes precedence over missing in the overall state", "[pr-merge-gate]") {
    std::map<std::string, GateState> reported = all_gates(GateState::Passing);
    reported["formatting-check"] = GateState::Failing;
    reported.erase("example-validation");

    const PullRequestQualityGate gate = evaluate_release_pr_gate("1", reported);
    CHECK(gate.overall_state == GateState::Failing);
    CHECK(gate.merge_blocked);
}

TEST_CASE("results for gates that are not required are ignored", "[pr-merge-gate]") {
    std::map<std::string, GateState> reported = all_gates(GateState::Passing);
    reported["optional-lint"] = GateState::Failing;

    const PullRequestQualityGate gate = evaluate_release_pr_gate("1", reported);
    CHECK(gate.gate_results.count("optional-lint") == 0);
    CHECK(gate.overall_state == GateState::Passing);
    CHECK_FALSE(gate.merge_blocked);
}

TEST_CASE("every combination of gate states yields a valid gate that blocks unless all pass",
          "[pr-merge-gate]") {
    const std::vector<std::string>& names = required_gate_names();
    const GateState states[] = {GateState::Missing, GateState::Failing, GateState::Passing};

    std::size_t combinations = 1;
    for (std::size_t i = 0; i < names.size(); ++i) {
        combinations *= 3;
    }

    for (std::size_t combination = 0; combination < combinations; ++combination) {
        std::map<std::string, GateState> reported;
        bool all_passing = true;
        std::size_t rest = combination;
        for (const std::string& name : names) {
            const GateState state = states[rest % 3];
            rest /= 3;
            reported[name] = state;
            all_passing = all_passing && state == GateState::Passing;
        }

        const PullRequestQualityGate gate = evaluate_release_pr_gate("1", reported);
        CAPTURE(combination);
        CHECK(gate.validate().empty());
        CHECK(gate.merge_blocked == !all_passing);
        CHECK((gate.overall_state == GateState::Passing) == all_passing);
    }
}

TEST_CASE("evaluation records when it happened", "[pr-merge-gate]") {
    const auto when = std::chrono::system_clock::time_point{std::chrono::seconds(1700000000)};
    CHECK(evaluate_release_pr_gate("1", {}, when).evaluated_at == when);
}

TEST_CASE("the gate report names the pull request, each gate state, and the verdict",
          "[pr-merge-gate]") {
    std::map<std::string, GateState> reported = all_gates(GateState::Passing);
    reported["static-analysis-check"] = GateState::Failing;
    reported.erase("controller-board-build-test");

    const std::string report = format_gate_report(evaluate_release_pr_gate("PR-99", reported));
    CHECK_THAT(report, ContainsSubstring("Pull request PR-99"));
    CHECK_THAT(report, ContainsSubstring("example-validation: passing"));
    CHECK_THAT(report, ContainsSubstring("static-analysis-check: failing"));
    CHECK_THAT(report, ContainsSubstring("controller-board-build-test: missing"));
    CHECK_THAT(report, ContainsSubstring("Overall: failing"));
    CHECK_THAT(report, ContainsSubstring("Merge: blocked"));

    const std::string eligible =
        format_gate_report(evaluate_release_pr_gate("PR-100", all_gates(GateState::Passing)));
    CHECK_THAT(eligible, ContainsSubstring("Merge: eligible"));
}
