#pragma once

#include "command_dispatch.hpp"

#include <iosfwd>

namespace ledart::cli {

// `ledart generate --image <path> --out <dir> [--profile v1-baseline]`: validates the profile
// against the v1 baseline and runs the image-to-app pipeline (load -> fit -> quantize -> write)
// per specs/002-image-to-app/contracts/cli-generate-contract.md. The human-readable summary goes
// to `out`, diagnostics to `err`. Returns kExitOk on success; on failure returns kExitFailure and
// no project files are written to the output directory.
int generate_command(const GenerateOptions& options, std::ostream& out, std::ostream& err);

} // namespace ledart::cli
