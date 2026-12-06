#pragma once

#include "diagnostics.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace ledart::generator {

// Supported source image formats (data-model.md, "Source Image"). Detection is
// by magic bytes, never by file extension.
enum class ImageFormat { Png, Jpeg, Bmp };

const char* to_string(ImageFormat format);

// Stable provenance recorded in the generated README. The source path is
// deliberately not part of this record (determinism, research Decision 7).
struct SourceMeta {
    ImageFormat format{ImageFormat::Png};
    int width_px{0};
    int height_px{0};
};

// A validated and decoded source image: opaque RGB pixels (source alpha is
// composited onto the black letterbox background) plus provenance metadata.
struct LoadedImage : SourceMeta {
    bool has_alpha{false};
    std::vector<std::uint8_t> pixels; // row-major RGB, width * height * 3 bytes
};

// Loads `path`, detects the format from magic bytes, rejects animated and
// oversized inputs, and decodes RGBA with alpha composited onto black.
// On success `image` is filled and the returned diagnostics are empty; on
// failure `image` is untouched and the diagnostics follow the Error Contract
// in specs/002-image-to-app/contracts/cli-generate-contract.md.
std::vector<Diagnostic> load_image(const std::string& path, LoadedImage& image);

} // namespace ledart::generator
