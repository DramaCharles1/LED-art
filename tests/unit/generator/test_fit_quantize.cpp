#include "canvas.hpp"
#include "fit_transform.hpp"
#include "image_loader.hpp"
#include "quantizer.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

using ledart::generator::fit_to_panel;
using ledart::generator::FittedImage;
using ledart::generator::load_image;
using ledart::generator::LoadedImage;
using ledart::generator::nearest_8bit_channel;
using ledart::generator::quantize_to_rgb888;

namespace {

std::string fixture_path(const char* name) {
    return (std::filesystem::path(LEDART_FIXTURES_DIR) / "images" / name).string();
}

std::vector<std::uint8_t> solid(int width, int height, std::uint8_t r, std::uint8_t g,
                                std::uint8_t b) {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height * 3);
    for (std::size_t i = 0; i < static_cast<std::size_t>(width) * height; ++i) {
        pixels[i * 3] = r;
        pixels[i * 3 + 1] = g;
        pixels[i * 3 + 2] = b;
    }
    return pixels;
}

ledart::Rgb panel_pixel(const FittedImage& fitted, int x, int y) {
    const int panel_width = ledart::baseline_board_profile().width_px;
    const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(panel_width) +
                           static_cast<std::size_t>(x)) *
                          3;
    return ledart::Rgb{fitted.pixels[i], fitted.pixels[i + 1], fitted.pixels[i + 2]};
}

FittedImage fit(const std::vector<std::uint8_t>& pixels, int width, int height) {
    FittedImage fitted;
    REQUIRE(fit_to_panel(pixels, width, height, fitted).empty());
    return fitted;
}

} // namespace

TEST_CASE("square image is scaled to the panel height and centered horizontally",
          "[generator][fit]") {
    // 16x16 white: scale = min(64/16, 32/16) = 2 -> 32x32, centered at (16, 0).
    const FittedImage fitted = fit(solid(16, 16, 255, 255, 255), 16, 16);

    CHECK(fitted.fit_width == 32);
    CHECK(fitted.fit_height == 32);
    CHECK(fitted.offset_x == 16);
    CHECK(fitted.offset_y == 0);
    REQUIRE(fitted.pixels.size() == 64 * 32 * 3);

    // Letterbox stays black outside the fitted block.
    CHECK(panel_pixel(fitted, 15, 0) == ledart::Rgb{0, 0, 0});
    CHECK(panel_pixel(fitted, 48, 0) == ledart::Rgb{0, 0, 0});
    CHECK(panel_pixel(fitted, 15, 31) == ledart::Rgb{0, 0, 0});
    CHECK(panel_pixel(fitted, 48, 31) == ledart::Rgb{0, 0, 0});
    // Solid input stays solid inside the block (any normalized filter).
    CHECK(panel_pixel(fitted, 16, 0) == ledart::Rgb{255, 255, 255});
    CHECK(panel_pixel(fitted, 47, 0) == ledart::Rgb{255, 255, 255});
    CHECK(panel_pixel(fitted, 16, 31) == ledart::Rgb{255, 255, 255});
    CHECK(panel_pixel(fitted, 47, 31) == ledart::Rgb{255, 255, 255});
}

TEST_CASE("larger image is downscaled to fill the panel", "[generator][fit]") {
    // 128x64 red: scale = min(64/128, 32/64) = 0.5 -> exactly 64x32.
    const FittedImage fitted = fit(solid(128, 64, 255, 0, 0), 128, 64);

    CHECK(fitted.fit_width == 64);
    CHECK(fitted.fit_height == 32);
    CHECK(fitted.offset_x == 0);
    CHECK(fitted.offset_y == 0);
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 64; ++x) {
            INFO("pixel " << x << ", " << y);
            CHECK(panel_pixel(fitted, x, y) == ledart::Rgb{255, 0, 0});
        }
    }
}

TEST_CASE("exact panel-sized input is copied 1:1", "[generator][fit]") {
    std::vector<std::uint8_t> pattern(64 * 32 * 3);
    for (std::size_t i = 0; i < pattern.size(); ++i) {
        pattern[i] = static_cast<std::uint8_t>((i * 13 + 5) % 256);
    }

    const FittedImage fitted = fit(pattern, 64, 32);
    CHECK(fitted.fit_width == 64);
    CHECK(fitted.fit_height == 32);
    CHECK(fitted.offset_x == 0);
    CHECK(fitted.offset_y == 0);
    CHECK(fitted.pixels == pattern);
}

TEST_CASE("1x1 image is upscaled to a centered square", "[generator][fit]") {
    LoadedImage image;
    REQUIRE(load_image(fixture_path("sample.jpg"), image).empty());

    const FittedImage fitted = fit(image.pixels, image.width_px, image.height_px);
    CHECK(fitted.fit_width == 32);
    CHECK(fitted.fit_height == 32);
    CHECK(fitted.offset_x == 16);
    CHECK(fitted.offset_y == 0);
    // The gray level is constant, so the filter reproduces it exactly.
    CHECK(panel_pixel(fitted, 16, 0) == ledart::Rgb{190, 190, 190});
    CHECK(panel_pixel(fitted, 47, 31) == ledart::Rgb{190, 190, 190});
    CHECK(panel_pixel(fitted, 15, 0) == ledart::Rgb{0, 0, 0});
}

TEST_CASE("fit output is deterministic across runs", "[generator][fit]") {
    const std::vector<std::uint8_t> input = solid(16, 16, 12, 34, 56);
    const FittedImage first = fit(input, 16, 16);
    const FittedImage second = fit(input, 16, 16);
    CHECK(first.pixels == second.pixels);
    CHECK(first.fit_width == second.fit_width);
    CHECK(first.fit_height == second.fit_height);
    CHECK(first.offset_x == second.offset_x);
    CHECK(first.offset_y == second.offset_y);

    // Downscale path too.
    const std::vector<std::uint8_t> large = solid(128, 64, 12, 34, 56);
    CHECK(fit(large, 128, 64).pixels == fit(large, 128, 64).pixels);
}

TEST_CASE("quantized fixture matches the nearest-color policy", "[generator][quantize]") {
    LoadedImage image;
    REQUIRE(load_image(fixture_path("sample.png"), image).empty());
    const FittedImage fitted = fit(image.pixels, image.width_px, image.height_px);
    const std::vector<std::uint8_t> quantized = quantize_to_rgb888(fitted.pixels);

    // v1: the nearest RGB888 value of an 8-bit channel is the value itself,
    // so the quantized buffer is byte-identical to the fitted buffer.
    REQUIRE(quantized.size() == 64 * 32 * 3);
    CHECK(quantized == fitted.pixels);

    for (std::size_t i = 0; i < 64 * 32; ++i) {
        // The fixture's constant blue channel passes through the cubic filter
        // exactly; the red/green ramps stay within a small overshoot of their
        // source ranges (cubic filter lobes at the clamped panel edges).
        const std::uint8_t r = quantized[i * 3];
        const std::uint8_t g = quantized[i * 3 + 1];
        const std::uint8_t b = quantized[i * 3 + 2];
        INFO("pixel " << i);
        CHECK(r <= 224);
        CHECK(g <= 200);
        CHECK(b == 128);
    }
}

TEST_CASE("nearest_8bit_channel rounds to the nearest representable value",
          "[generator][quantize]") {
    CHECK(nearest_8bit_channel(0, 3) == 0);
    CHECK(nearest_8bit_channel(1, 3) == 85);
    CHECK(nearest_8bit_channel(2, 3) == 170);
    CHECK(nearest_8bit_channel(3, 3) == 255);
    CHECK(nearest_8bit_channel(3, 7) == 109);
    CHECK(nearest_8bit_channel(255, 255) == 255);
    CHECK(nearest_8bit_channel(0, 255) == 0);
    CHECK(nearest_8bit_channel(7, 0) == 0); // degenerate source range
}

TEST_CASE("fit rejects invalid buffers", "[generator][fit]") {
    FittedImage fitted;
    CHECK_FALSE(fit_to_panel({}, 0, 0, fitted).empty());
    CHECK_FALSE(fit_to_panel(std::vector<std::uint8_t>{1, 2, 3}, 2, 2, fitted).empty());
}
