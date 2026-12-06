#include "fit_transform.hpp"

#include "board_profile.hpp"
#include "stb_image_resize2.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ledart::generator {

namespace {

constexpr const char* kPhase = "generate";
constexpr int kBytesPerPixel = 3;

Diagnostic failure(std::string message) {
    return make_error(kPhase, std::move(message));
}

} // namespace

std::vector<Diagnostic> fit_to_panel(const std::vector<std::uint8_t>& rgb_pixels, int width_px,
                                     int height_px, FittedImage& fitted) {
    const BoardProfile& panel = baseline_board_profile();

    if (width_px <= 0 || height_px <= 0) {
        return {failure("cannot fit an image with non-positive dimensions " +
                        std::to_string(width_px) + "x" + std::to_string(height_px))};
    }
    const std::size_t expected =
        static_cast<std::size_t>(width_px) * static_cast<std::size_t>(height_px) * kBytesPerPixel;
    if (rgb_pixels.size() != expected) {
        return {failure("pixel buffer has " + std::to_string(rgb_pixels.size()) + " bytes but a " +
                        std::to_string(width_px) + "x" + std::to_string(height_px) +
                        " image needs " + std::to_string(expected))};
    }

    // Largest scale that keeps the entire image on the panel (aspect ratio
    // preserved, FR-003); the rounded fitted size can never exceed the panel.
    const double scale = std::min(static_cast<double>(panel.width_px) / width_px,
                                  static_cast<double>(panel.height_px) / height_px);
    const int fit_width =
        std::max(1, std::min(panel.width_px, static_cast<int>(std::lround(width_px * scale))));
    const int fit_height =
        std::max(1, std::min(panel.height_px, static_cast<int>(std::lround(height_px * scale))));

    std::vector<std::uint8_t> resized;
    if (fit_width == width_px && fit_height == height_px) {
        resized = rgb_pixels; // 1:1 — keep the exact bytes
    } else {
        // stb simple API defaults: cubic filters (Catmull-Rom for upsampling,
        // Mitchell-Netravali for downsampling) with edge clamp
        // (research Decision 3).
        resized.resize(static_cast<std::size_t>(fit_width) * static_cast<std::size_t>(fit_height) *
                       kBytesPerPixel);
        const unsigned char* result = stbir_resize_uint8_linear(
            rgb_pixels.data(), width_px, height_px, width_px * kBytesPerPixel, resized.data(),
            fit_width, fit_height, fit_width * kBytesPerPixel, STBIR_RGB);
        if (result == nullptr) {
            return {failure("failed to resize the image to fit the " +
                            std::to_string(panel.width_px) + "x" + std::to_string(panel.height_px) +
                            " panel")};
        }
    }

    FittedImage result;
    result.fit_width = fit_width;
    result.fit_height = fit_height;
    result.offset_x = (panel.width_px - fit_width) / 2;
    result.offset_y = (panel.height_px - fit_height) / 2;
    result.pixels.assign(static_cast<std::size_t>(panel.width_px) *
                             static_cast<std::size_t>(panel.height_px) * kBytesPerPixel,
                         0); // black letterbox

    for (int y = 0; y < fit_height; ++y) {
        const std::size_t src = static_cast<std::size_t>(y) * fit_width * kBytesPerPixel;
        const std::size_t dst = (static_cast<std::size_t>(result.offset_y + y) *
                                     static_cast<std::size_t>(panel.width_px) +
                                 static_cast<std::size_t>(result.offset_x)) *
                                kBytesPerPixel;
        std::copy_n(resized.begin() + static_cast<std::ptrdiff_t>(src),
                    static_cast<std::size_t>(fit_width) * kBytesPerPixel,
                    result.pixels.begin() + static_cast<std::ptrdiff_t>(dst));
    }

    fitted = std::move(result);
    return {};
}

} // namespace ledart::generator
