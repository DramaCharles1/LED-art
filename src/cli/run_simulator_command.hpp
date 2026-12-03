#pragma once

#include "command_dispatch.hpp"

#include <iosfwd>

namespace ledart::cli {

// `ledart run --target simulator ...`: builds the application and runs it in the SDL2 simulator.
// Reports a failure (exit kExitFailure) when the CLI was built without the simulator.
int run_simulator_command(const RunOptions& options, std::ostream& out, std::ostream& err);

} // namespace ledart::cli
