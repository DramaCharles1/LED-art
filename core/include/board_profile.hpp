#pragma once

#include "diagnostics.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ledart {

// Identifier and hardware references of the single supported v1 profile
// (specs/001-hub75-cpp-visualizer/contracts/profile-contract.md).
inline constexpr std::string_view kBaselineProfileId = "v1-baseline";
inline constexpr std::string_view kBaselineControllerRef = "1005012196737264";
inline constexpr std::string_view kBaselinePanelRef = "1005004933061424";

// Declared hardware/simulator board configuration for runs.
struct BoardProfile {
    std::string profile_id;
    std::string panel_model_ref;
    std::string controller_model_ref;
    int width_px{0};
    int height_px{0};
    int chain_length{0};
    std::string scan_mode;

    // Returns one diagnostic per mismatching field; empty means the profile matches the baseline.
    //   Values MUST match baseline panel/controller profile in v1.
    //   Any non-matching dimension/configuration MUST be rejected.
    std::vector<Diagnostic> validate() const;
};

// The v1 baseline profile that every run must match.
const BoardProfile& baseline_board_profile();

} // namespace ledart
