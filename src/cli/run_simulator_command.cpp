#include "run_simulator_command.hpp"

#include "diagnostics.hpp"
#include "run_lifecycle.hpp"

#ifdef LEDART_HAS_SIMULATOR
#include "simulator_runtime.hpp"
#endif

#include <ostream>

namespace ledart::cli {

int run_simulator_command(const RunOptions& options, std::ostream& out, std::ostream& err) {
#ifdef LEDART_HAS_SIMULATOR
    SimulatorRuntime runtime;
    const BuildRunner runner;
    return execute_run(options, runtime, runner, out, err);
#else
    (void)out;
    err << format_diagnostic(
               make_error("run",
                          "This ledart binary was built without the simulator. Rebuild with "
                          "-DLEDART_BUILD_SIMULATOR=ON.",
                          "simulator"))
        << '\n';
    (void)options;
    return kExitFailure;
#endif
}

} // namespace ledart::cli
