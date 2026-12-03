#include "profile_validator.hpp"

#include <string>

namespace ledart {

std::optional<BoardProfile> resolve_profile(std::string_view profile_id) {
    if (profile_id == kBaselineProfileId) {
        return baseline_board_profile();
    }
    return std::nullopt;
}

ProfileValidationResult validate_profile_id(std::string_view profile_id) {
    const std::optional<BoardProfile> profile = resolve_profile(profile_id);
    if (!profile.has_value()) {
        return ProfileValidationResult{{make_error(
            "validation", "profile MUST be '" + std::string(kBaselineProfileId) +
                              "' in v1. Field 'profile' is '" + std::string(profile_id) +
                              "'. Use --profile " + std::string(kBaselineProfileId) + ".")}};
    }
    return validate_board_profile(*profile);
}

ProfileValidationResult validate_board_profile(const BoardProfile& profile) {
    return ProfileValidationResult{profile.validate()};
}

} // namespace ledart
