#include "board_profile.hpp"

#include <string>

namespace ledart {

const BoardProfile& baseline_board_profile() {
    static const BoardProfile baseline{std::string(kBaselineProfileId),
                                       std::string(kBaselinePanelRef),
                                       std::string(kBaselineControllerRef),
                                       64,
                                       32,
                                       1,
                                       "1/16"};
    return baseline;
}

namespace {

constexpr const char* kMatchRule = "Values MUST match baseline panel/controller profile in v1.";
constexpr const char* kRejectRule = "Any non-matching dimension/configuration MUST be rejected.";

void check_field(std::vector<Diagnostic>& out, const char* field, const std::string& actual,
                 const std::string& expected) {
    if (actual != expected) {
        out.push_back(make_error("validation", std::string(kMatchRule) + " Field '" + field +
                                                   "' is '" + actual + "' but baseline is '" +
                                                   expected + "'."));
    }
}

void check_field(std::vector<Diagnostic>& out, const char* field, int actual, int expected) {
    check_field(out, field, std::to_string(actual), std::to_string(expected));
}

} // namespace

std::vector<Diagnostic> BoardProfile::validate() const {
    const BoardProfile& baseline = baseline_board_profile();
    std::vector<Diagnostic> diagnostics;

    check_field(diagnostics, "profile_id", profile_id, baseline.profile_id);
    check_field(diagnostics, "controller_model_ref", controller_model_ref,
                baseline.controller_model_ref);
    check_field(diagnostics, "panel_model_ref", panel_model_ref, baseline.panel_model_ref);
    check_field(diagnostics, "width_px", width_px, baseline.width_px);
    check_field(diagnostics, "height_px", height_px, baseline.height_px);
    check_field(diagnostics, "chain_length", chain_length, baseline.chain_length);
    check_field(diagnostics, "scan_mode", scan_mode, baseline.scan_mode);

    if (!diagnostics.empty()) {
        diagnostics.push_back(make_error("validation", std::string(kRejectRule) + " Profile '" +
                                                           profile_id + "' is rejected."));
    }
    return diagnostics;
}

} // namespace ledart
