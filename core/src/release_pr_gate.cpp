#include "release_pr_gate.hpp"

#include <algorithm>

namespace ledart {

const char* to_string(GateState state) {
    switch (state) {
    case GateState::Missing:
        return "missing";
    case GateState::Failing:
        return "failing";
    case GateState::Passing:
        return "passing";
    }
    return "unknown";
}

std::optional<GateState> parse_gate_state(const std::string& text) {
    if (text == "missing") {
        return GateState::Missing;
    }
    if (text == "failing") {
        return GateState::Failing;
    }
    if (text == "passing") {
        return GateState::Passing;
    }
    return std::nullopt;
}

const std::vector<std::string>& required_gate_names() {
    static const std::vector<std::string> names{"example-validation", "formatting-check",
                                                "static-analysis-check", "simulator-build-test",
                                                "controller-board-build-test"};
    return names;
}

std::vector<Diagnostic> PullRequestQualityGate::validate() const {
    std::vector<Diagnostic> diagnostics;

    for (const std::string& name : required_gate_names()) {
        if (std::find(required_gates.begin(), required_gates.end(), name) == required_gates.end()) {
            diagnostics.push_back(
                make_error("validation", "required_gates MUST include all five required CI quality "
                                         "gates. Missing '" +
                                             name + "'."));
        }
    }
    for (const std::string& name : required_gates) {
        if (gate_results.find(name) == gate_results.end()) {
            diagnostics.push_back(
                make_error("validation", "gate_results MUST contain one result for every entry in "
                                         "required_gates. Missing result for '" +
                                             name + "'."));
        }
    }
    if (overall_state != GateState::Passing && !merge_blocked) {
        diagnostics.push_back(make_error(
            "validation", "If overall_state is missing or failing, merge_blocked MUST be true."));
    }
    if (overall_state == GateState::Passing && merge_blocked) {
        diagnostics.push_back(
            make_error("validation", "If overall_state is passing, merge_blocked MUST be false."));
    }
    return diagnostics;
}

} // namespace ledart
