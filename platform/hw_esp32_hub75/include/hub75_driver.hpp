#pragma once

#include "board_profile.hpp"
#include "canvas.hpp"
#include "diagnostics.hpp"

#include <vector>

namespace ledart {

// Boundary between the hardware runtime and whatever drives the HUB75 panel. On the baseline
// controller it is `Esp32Hub75Driver`; host tests substitute a recording double.
class Hub75Driver {
public:
    virtual ~Hub75Driver() = default;

    // Brings the panel up for `profile`. Returns false and appends a diagnostic on failure.
    virtual bool begin(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) = 0;

    // Pushes `canvas` to the panel.
    virtual void show(const Canvas& canvas) = 0;

    // Blanks and releases the panel. Safe to call when not begun.
    virtual void end() = 0;
};

} // namespace ledart
