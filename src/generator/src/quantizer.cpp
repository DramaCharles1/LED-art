#include "quantizer.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace ledart::generator {

std::uint8_t nearest_8bit_channel(int channel, int max_source) {
    if (max_source <= 0) {
        return 0;
    }
    const int nearest = (channel * 255 + max_source / 2) / max_source;
    return static_cast<std::uint8_t>(std::clamp(nearest, 0, 255));
}

std::vector<std::uint8_t> quantize_to_rgb888(const std::vector<std::uint8_t>& rgb_pixels) {
    // v1: source channels are already 8-bit, so nearest_8bit_channel is exact
    // for max_source == 255. The explicit pass keeps the no-dithering mapping
    // policy (FR-008) in one place.
    std::vector<std::uint8_t> quantized;
    quantized.reserve(rgb_pixels.size());
    for (const std::uint8_t channel : rgb_pixels) {
        quantized.push_back(nearest_8bit_channel(channel, 255));
    }
    return quantized;
}

} // namespace ledart::generator
