#include "release_pr_gate_evaluator.hpp"

namespace ledart {

PullRequestQualityGate
evaluate_release_pr_gate(const std::string& pr_id, const std::map<std::string, GateState>& reported,
                         std::chrono::system_clock::time_point evaluated_at) {
    PullRequestQualityGate gate;
    gate.pr_id = pr_id;
    gate.required_gates = required_gate_names();
    gate.evaluated_at = evaluated_at;

    bool any_failing = false;
    bool any_missing = false;
    for (const std::string& name : gate.required_gates) {
        const auto found = reported.find(name);
        const GateState state = found != reported.end() ? found->second : GateState::Missing;
        gate.gate_results[name] = state;
        any_failing = any_failing || state == GateState::Failing;
        any_missing = any_missing || state == GateState::Missing;
    }

    if (any_failing) {
        gate.overall_state = GateState::Failing;
    } else if (any_missing) {
        gate.overall_state = GateState::Missing;
    } else {
        gate.overall_state = GateState::Passing;
    }
    gate.merge_blocked = gate.overall_state != GateState::Passing;
    return gate;
}

std::string format_gate_report(const PullRequestQualityGate& gate) {
    std::string report = "Pull request " + gate.pr_id + "\n";
    for (const std::string& name : gate.required_gates) {
        const auto found = gate.gate_results.find(name);
        const GateState state =
            found != gate.gate_results.end() ? found->second : GateState::Missing;
        report += "  " + name + ": " + to_string(state) + "\n";
    }
    report += std::string("Overall: ") + to_string(gate.overall_state) + "\n";
    report += gate.merge_blocked ? "Merge: blocked\n" : "Merge: eligible\n";
    return report;
}

} // namespace ledart
