#include "canvas.hpp"
#include "image_loader.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <filesystem>
#include <fstream>
#include <string>

using Catch::Matchers::ContainsSubstring;
using ledart::generator::ImageFormat;
using ledart::generator::load_image;
using ledart::generator::LoadedImage;

namespace {

std::string fixture_path(const char* name) {
    return (std::filesystem::path(LEDART_FIXTURES_DIR) / "images" / name).string();
}

ledart::Rgb pixel_at(const LoadedImage& image, int x, int y) {
    const std::size_t i = (static_cast<std::size_t>(y) * static_cast<std::size_t>(image.width_px) +
                           static_cast<std::size_t>(x)) *
                          3;
    return ledart::Rgb{image.pixels[i], image.pixels[i + 1], image.pixels[i + 2]};
}

} // namespace

TEST_CASE("missing input reports the path and I/O reason", "[generator][image-loader]") {
    const std::string path = fixture_path("does-not-exist.png");
    LoadedImage image;
    const auto diagnostics = load_image(path, image);
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("cannot read image file"));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring(path));
    CHECK(image.pixels.empty());
}

TEST_CASE("unsupported format lists the supported formats", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("unsupported.dat"), image);
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("PNG"));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("JPEG"));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("BMP"));
    CHECK(image.pixels.empty());
}

TEST_CASE("corrupt file reports a decode failure with the path", "[generator][image-loader]") {
    const std::string path = fixture_path("corrupt.png");
    LoadedImage image;
    const auto diagnostics = load_image(path, image);
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("cannot decode image file"));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring(path));
    CHECK(image.pixels.empty());
}

TEST_CASE("animated GIF is rejected as non-static", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("animated.gif"), image);
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("v1 supports static images only"));
    CHECK(image.pixels.empty());
}

TEST_CASE("APNG with an acTL chunk is rejected as non-static", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("apng.png"), image);
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("v1 supports static images only"));
    CHECK(image.pixels.empty());
}

TEST_CASE("oversized dimensions are rejected with the limit", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("oversized.png"), image);
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("5000x1"));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("4096x4096"));
    CHECK(image.pixels.empty());
}

TEST_CASE("alpha is composited onto the black background", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("sample_alpha.png"), image);
    REQUIRE(diagnostics.empty());
    CHECK(image.format == ImageFormat::Png);
    CHECK(image.width_px == 2);
    CHECK(image.height_px == 1);
    CHECK(image.has_alpha);
    // Red at 50% alpha -> (128, 0, 0); fully transparent blue -> (0, 0, 0).
    REQUIRE(image.pixels.size() == 6);
    CHECK(pixel_at(image, 0, 0) == ledart::Rgb{128, 0, 0});
    CHECK(pixel_at(image, 1, 0) == ledart::Rgb{0, 0, 0});
}

TEST_CASE("PNG fixture decodes with known pixels", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("sample.png"), image);
    REQUIRE(diagnostics.empty());
    CHECK(image.format == ImageFormat::Png);
    CHECK(image.width_px == 8);
    CHECK(image.height_px == 4);
    CHECK_FALSE(image.has_alpha);
    REQUIRE(image.pixels.size() == 8 * 4 * 3);
    CHECK(pixel_at(image, 0, 0) == ledart::Rgb{0, 0, 128});
    CHECK(pixel_at(image, 7, 3) == ledart::Rgb{217, 189, 128});
}

TEST_CASE("JPEG fixture decodes with known pixels", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("sample.jpg"), image);
    REQUIRE(diagnostics.empty());
    CHECK(image.format == ImageFormat::Jpeg);
    CHECK(image.width_px == 1);
    CHECK(image.height_px == 1);
    CHECK_FALSE(image.has_alpha);
    REQUIRE(image.pixels.size() == 3);
    CHECK(pixel_at(image, 0, 0) == ledart::Rgb{190, 190, 190});
}

TEST_CASE("BMP fixture decodes with known pixels", "[generator][image-loader]") {
    LoadedImage image;
    const auto diagnostics = load_image(fixture_path("sample.bmp"), image);
    REQUIRE(diagnostics.empty());
    CHECK(image.format == ImageFormat::Bmp);
    CHECK(image.width_px == 8);
    CHECK(image.height_px == 4);
    CHECK_FALSE(image.has_alpha);
    REQUIRE(image.pixels.size() == 8 * 4 * 3);
    CHECK(pixel_at(image, 0, 0) == ledart::Rgb{128, 0, 0});
    CHECK(pixel_at(image, 7, 3) == ledart::Rgb{128, 189, 217});
}

TEST_CASE("format is detected by magic bytes, not by file extension", "[generator][image-loader]") {
    ledart::test::TempDir dir;
    const std::filesystem::path disguised = dir.path() / "not-a-jpeg.png";
    {
        std::ifstream source(fixture_path("sample.jpg"), std::ios::binary);
        std::ofstream target(disguised, std::ios::binary);
        target << source.rdbuf();
    }

    LoadedImage image;
    const auto diagnostics = load_image(disguised.string(), image);
    REQUIRE(diagnostics.empty());
    CHECK(image.format == ImageFormat::Jpeg);
    CHECK(image.width_px == 1);
    CHECK(image.height_px == 1);
}
