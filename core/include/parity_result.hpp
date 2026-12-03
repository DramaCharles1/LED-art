#pragma once

#include "diagnostics.hpp"

#include <optional>
#include <string>
#include <vector>

namespace ledart {

enum class SignoffStatus { Accepted, Rejected };

const char* to_string(SignoffStatus status);
std::optional<SignoffStatus> parse_signoff_status(const std::string& text);

// Sign-off outcome comparing simulator and hardware behavior for one reference scenario.
struct ParityResult {
    std::string parity_id;
    std::string scenario_id;
    std::string sim_run_id;
    std::string hw_run_id;
    std::optional<SignoffStatus> signoff_status; // empty while the result is still a draft
    std::string signed_by;
    std::string notes;

    // Each reference scenario MUST have an explicit sign-off status.
    // v1 allows self-sign-off by the single operator, so signed_by is never compared against
    // any other identity.
    std::vector<Diagnostic> validate() const;
};

// Every id in `reference_scenarios` MUST have at least one result with an explicit sign-off.
std::vector<Diagnostic>
validate_signoff_coverage(const std::vector<std::string>& reference_scenarios,
                          const std::vector<ParityResult>& results);

} // namespace ledart
