#pragma once

#include <optional>
#include <string_view>

namespace ledart {

// The two supported v1 run targets (see specs/001-hub75-cpp-visualizer/contracts/cli-contract.md).
enum class BuildTarget { Simulator, HardwareBaseline };

inline bool is_supported_target(BuildTarget target) {
    return target == BuildTarget::Simulator || target == BuildTarget::HardwareBaseline;
}

inline const char* to_string(BuildTarget target) {
    switch (target) {
    case BuildTarget::Simulator:
        return "simulator";
    case BuildTarget::HardwareBaseline:
        return "hardware-baseline";
    }
    return "unknown";
}

inline std::optional<BuildTarget> parse_build_target(std::string_view text) {
    if (text == "simulator") {
        return BuildTarget::Simulator;
    }
    if (text == "hardware-baseline") {
        return BuildTarget::HardwareBaseline;
    }
    return std::nullopt;
}

} // namespace ledart
