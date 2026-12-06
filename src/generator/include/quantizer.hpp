#pragma once

#include <cstdint>
#include <vector>

namespace ledart::generator {

// Maps panel pixels to the RGB888 canvas representation with nearest-color
// per-channel mapping (FR-008, research Decision 4). No dithering; deterministic.
//
// v1: the loader and fit stages already produce 8 bits per channel, so the
// nearest 8-bit value is the value itself. The stage exists so a future panel
// depth change has a single mapping point; the hardware adapter still owns the
// PWM bit-depth reduction (research Decision 4).
std::vector<std::uint8_t> quantize_to_rgb888(const std::vector<std::uint8_t>& rgb_pixels);

// Nearest representable 8-bit value for a source channel whose range is
// [0, max_source]: round(channel * 255 / max_source).
std::uint8_t nearest_8bit_channel(int channel, int max_source);

} // namespace ledart::generator
