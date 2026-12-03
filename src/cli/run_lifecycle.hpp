#pragma once

#include "build_runner.hpp"
#include "command_dispatch.hpp"
#include "platform_runtime.hpp"

#include <iosfwd>

namespace ledart::cli {

// While alive, SIGINT and SIGTERM request a graceful stop instead of killing the process, so a
// running application can be stopped from the terminal and its session ends as `Stopped`.
class ScopedStopSignal {
public:
    ScopedStopSignal();
    ~ScopedStopSignal();
    ScopedStopSignal(const ScopedStopSignal&) = delete;
    ScopedStopSignal& operator=(const ScopedStopSignal&) = delete;

    static bool requested();

private:
    struct Saved;
    Saved* saved_;
};

// Runs the application described by `options` on `runtime` as one managed run session: begins the
// session, drives it through the shared build-run pipeline, honors stop signals, and reports.
// Status lines go to `out`, diagnostics to `err`.
// Returns kExitOk when the run completed or was stopped, kExitFailure when it failed.
int execute_run(const RunOptions& options, PlatformRuntime& runtime, const BuildRunner& runner,
                std::ostream& out, std::ostream& err);

} // namespace ledart::cli
