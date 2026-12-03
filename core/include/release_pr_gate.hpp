#pragma once

#include "diagnostics.hpp"

#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ledart {

enum class GateState { Missing, Failing, Passing };

const char* to_string(GateState state);
std::optional<GateState> parse_gate_state(const std::string& text);

// The five required CI quality gates from contracts/release-gate-contract.md.
const std::vector<std::string>& required_gate_names();

// Merge-gate status for one pull request.
struct PullRequestQualityGate {
    std::string pr_id;
    std::vector<std::string> required_gates;
    std::map<std::string, GateState> gate_results;
    GateState overall_state{GateState::Missing};
    bool merge_blocked{true};
    std::chrono::system_clock::time_point evaluated_at{};

    // Returns one diagnostic per violated rule; empty means valid.
    //   required_gates MUST include all five required CI quality gates.
    //   gate_results MUST contain one result for every entry in required_gates.
    //   If overall_state is missing or failing, merge_blocked MUST be true.
    //   If overall_state is passing, merge_blocked MUST be false.
    std::vector<Diagnostic> validate() const;
};

} // namespace ledart
