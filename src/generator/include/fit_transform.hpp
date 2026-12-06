#pragma once

#include "diagnostics.hpp"

#include <cstdint>
#include <vector>

namespace ledart::generator {

// Letterboxed placement of the source image on the target panel
// (data-model.md, "fitted_meta").
struct FittedMeta {
    int fit_width{0};
    int fit_height{0};
    int offset_x{0};
    int offset_y{0};
};

// The fitted, panel-sized image ready for quantization.
struct FittedImage : FittedMeta {
    std::vector<std::uint8_t> pixels; // row-major RGB, panel width * height * 3 bytes
};

// Scales `rgb_pixels` (width_px x height_px, row-major RGB) to fit the baseline
// panel (ledart::baseline_board_profile(), 64x32) preserving aspect ratio, and
// centers the result on a black-filled panel buffer (letterbox, FR-003).
// On success `fitted` is filled and the returned diagnostics are empty.
std::vector<Diagnostic> fit_to_panel(const std::vector<std::uint8_t>& rgb_pixels, int width_px,
                                     int height_px, FittedImage& fitted);

} // namespace ledart::generator
