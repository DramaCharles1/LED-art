#pragma once

#include "board_profile.hpp"
#include "diagnostics.hpp"

#include <optional>
#include <string_view>
#include <vector>

namespace ledart {

struct ProfileValidationResult {
    std::vector<Diagnostic> diagnostics;

    bool valid() const { return !has_errors(diagnostics); }
};

// Returns the profile registered under `profile_id`. In v1 only "v1-baseline" exists.
std::optional<BoardProfile> resolve_profile(std::string_view profile_id);

// Validates a profile identifier (for example the value of `--profile`). Unknown identifiers are
// rejected; a known identifier is additionally checked against the baseline references.
ProfileValidationResult validate_profile_id(std::string_view profile_id);

// Validates a fully specified profile against the baseline. Any mismatch is rejected and the
// diagnostics name each mismatching field.
ProfileValidationResult validate_board_profile(const BoardProfile& profile);

} // namespace ledart
