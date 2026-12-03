#include "run_hardware_command.hpp"

#include "hardware_runtime.hpp"
#include "run_lifecycle.hpp"

#include <ostream>

namespace ledart::cli {

namespace {

// Stands in for the controller link on the host: it never starts, and says how to proceed.
class UnavailableControllerDriver : public Hub75Driver {
public:
    bool begin(const BoardProfile&, std::vector<Diagnostic>& diagnostics) override {
        diagnostics.push_back(make_error(
            "run",
            "No baseline controller is reachable from this ledart binary. Build and flash the "
            "controller firmware as described in docs/hardware/baseline-deployment.md.",
            to_string(BuildTarget::HardwareBaseline)));
        return false;
    }
    void show(const Canvas&) override {}
    void end() override {}
};

} // namespace

int run_hardware_command(const RunOptions& options, Hub75Driver& driver, std::ostream& out,
                         std::ostream& err) {
    HardwareRuntime runtime(driver);
    const BuildRunner runner;
    return execute_run(options, runtime, runner, out, err);
}

int run_hardware_command(const RunOptions& options, std::ostream& out, std::ostream& err) {
    UnavailableControllerDriver driver;
    return run_hardware_command(options, driver, out, err);
}

} // namespace ledart::cli
