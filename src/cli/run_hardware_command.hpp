#pragma once

#include "command_dispatch.hpp"
#include "hub75_driver.hpp"

#include <iosfwd>

namespace ledart::cli {

// `ledart run --target hardware-baseline ...`: builds the application with the shared build-run
// pipeline and presents its frames through `driver` on the baseline panel.
int run_hardware_command(const RunOptions& options, Hub75Driver& driver, std::ostream& out,
                         std::ostream& err);

// Same, using the controller link of this build. The host binary has no link to a controller, so
// the run fails with a diagnostic that points to the firmware deployment guide.
int run_hardware_command(const RunOptions& options, std::ostream& out, std::ostream& err);

} // namespace ledart::cli
