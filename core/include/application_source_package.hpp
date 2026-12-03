#pragma once

#include "build_target.hpp"
#include "diagnostics.hpp"

#include <chrono>
#include <string>
#include <vector>

namespace ledart {

// User-provided C++ application inputs used for build and run.
struct ApplicationSourcePackage {
    std::string package_id;
    std::string entry_file; // relative to source_root
    std::string source_root;
    BuildTarget build_profile{BuildTarget::Simulator};
    std::chrono::system_clock::time_point updated_at{};

    // Returns one diagnostic per violated rule; empty means valid.
    //   entry_file MUST exist under source_root.
    //   build_profile MUST be one of supported v1 target values.
    std::vector<Diagnostic> validate() const;
};

} // namespace ledart
