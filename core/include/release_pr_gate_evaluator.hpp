#pragma once

#include "release_pr_gate.hpp"

#include <chrono>
#include <map>
#include <string>

namespace ledart {

// Evaluates the merge gate for one pull request from the CI results that were reported.
//
// Every required gate (see required_gate_names()) gets a result: the reported one, or `Missing`
// when CI reported nothing for it. Results for names that are not required gates are ignored.
// overall_state is `Failing` when any required gate fails, otherwise `Missing` when any is
// missing, otherwise `Passing`. merge_blocked is true unless overall_state is `Passing`.
// The returned gate always satisfies PullRequestQualityGate::validate().
PullRequestQualityGate evaluate_release_pr_gate(
    const std::string& pr_id, const std::map<std::string, GateState>& reported,
    std::chrono::system_clock::time_point evaluated_at = std::chrono::system_clock::now());

// Audit text: the pull request identifier, the state of each required gate, and the merge verdict
// (contracts/release-gate-contract.md, "Evidence and Audit").
std::string format_gate_report(const PullRequestQualityGate& gate);

} // namespace ledart
