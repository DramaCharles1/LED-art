#pragma once

#include "command_dispatch.hpp"

#include <iosfwd>

namespace ledart::cli {

// `ledart validate-profile --profile <id>`: accepts only the v1 baseline profile. On a mismatch
// it exits kExitFailure and the diagnostics on `err` name the mismatching field.
int validate_profile_command(const ValidateProfileOptions& options, std::ostream& out,
                             std::ostream& err);

} // namespace ledart::cli
