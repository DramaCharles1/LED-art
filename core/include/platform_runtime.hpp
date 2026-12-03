#pragma once

#include "board_profile.hpp"
#include "canvas.hpp"
#include "diagnostics.hpp"

#include <vector>

namespace ledart {

enum class PresentResult {
    Continue,      // keep running
    QuitRequested, // the operator closed the display; the run should stop
};

// Boundary between the shared run pipeline and a platform adapter (simulator window, hardware
// driver). Adapters only handle display and board I/O; application logic never reaches them.
class PlatformRuntime {
public:
    virtual ~PlatformRuntime() = default;

    virtual const char* name() const = 0;

    // Opens the display for `profile`. Returns false and appends a diagnostic on failure.
    virtual bool start(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) = 0;

    // Shows `canvas` and handles pending display events.
    virtual PresentResult present(const Canvas& canvas) = 0;

    // Releases the display. Safe to call when not started; a stopped runtime may be started again.
    virtual void stop() = 0;
};

} // namespace ledart
