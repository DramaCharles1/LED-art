#include "validate_profile_command.hpp"

#include "profile_validator.hpp"

#include <ostream>

namespace ledart::cli {

int validate_profile_command(const ValidateProfileOptions& options, std::ostream& out,
                             std::ostream& err) {
    const ProfileValidationResult result = validate_profile_id(options.profile);
    if (!result.valid()) {
        err << format_diagnostics(result.diagnostics);
        return kExitFailure;
    }

    const BoardProfile& baseline = baseline_board_profile();
    out << "Profile '" << options.profile << "' matches the v1 baseline.\n"
        << "  panel: " << baseline.width_px << "x" << baseline.height_px << ", chain "
        << baseline.chain_length << ", scan " << baseline.scan_mode << "\n"
        << "  controller reference: " << baseline.controller_model_ref << "\n"
        << "  panel reference: " << baseline.panel_model_ref << "\n";
    return kExitOk;
}

} // namespace ledart::cli
