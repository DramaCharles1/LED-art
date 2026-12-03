#include "parity_result.hpp"

namespace ledart {

const char* to_string(SignoffStatus status) {
    switch (status) {
    case SignoffStatus::Accepted:
        return "accepted";
    case SignoffStatus::Rejected:
        return "rejected";
    }
    return "unknown";
}

std::optional<SignoffStatus> parse_signoff_status(const std::string& text) {
    if (text == "accepted") {
        return SignoffStatus::Accepted;
    }
    if (text == "rejected") {
        return SignoffStatus::Rejected;
    }
    return std::nullopt;
}

namespace {

constexpr const char* kSignoffRule =
    "Each reference scenario MUST have an explicit sign-off status.";

void require_present(std::vector<Diagnostic>& out, const char* field, const std::string& value) {
    if (value.empty()) {
        out.push_back(make_error("validation", std::string(field) + " MUST be set."));
    }
}

} // namespace

std::vector<Diagnostic> ParityResult::validate() const {
    std::vector<Diagnostic> diagnostics;

    if (!signoff_status.has_value()) {
        diagnostics.push_back(
            make_error("validation", std::string(kSignoffRule) + " Scenario '" + scenario_id +
                                         "' has no accepted or rejected status."));
    }
    require_present(diagnostics, "parity_id", parity_id);
    require_present(diagnostics, "scenario_id", scenario_id);
    require_present(diagnostics, "sim_run_id", sim_run_id);
    require_present(diagnostics, "hw_run_id", hw_run_id);
    require_present(diagnostics, "signed_by", signed_by);
    return diagnostics;
}

std::vector<Diagnostic>
validate_signoff_coverage(const std::vector<std::string>& reference_scenarios,
                          const std::vector<ParityResult>& results) {
    std::vector<Diagnostic> diagnostics;
    for (const std::string& scenario : reference_scenarios) {
        bool signed_off = false;
        for (const ParityResult& result : results) {
            if (result.scenario_id == scenario && result.signoff_status.has_value()) {
                signed_off = true;
                break;
            }
        }
        if (!signed_off) {
            diagnostics.push_back(make_error("validation", std::string(kSignoffRule) +
                                                               " Scenario '" + scenario +
                                                               "' has no sign-off."));
        }
    }
    return diagnostics;
}

} // namespace ledart
