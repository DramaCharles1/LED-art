#include "image_loader.hpp"

#include "stb_image.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

namespace ledart::generator {

namespace {

constexpr const char* kPhase = "generate";

// Maximum accepted width/height per research Decision 5 (checked before the
// full decode so oversized inputs never consume the decode memory).
constexpr int kMaxDimension = 4096;

Diagnostic failure(std::string message) {
    return make_error(kPhase, std::move(message));
}

bool starts_with(const std::vector<std::uint8_t>& bytes, const unsigned char* magic,
                 std::size_t length) {
    return bytes.size() >= length && std::equal(magic, magic + length, bytes.begin());
}

bool is_animated_gif(const std::vector<std::uint8_t>& bytes) {
    // GIFs are always multi-frame in the v1 model and are rejected outright
    // (FR-011, research Decision 2).
    static constexpr unsigned char kGif87a[] = {'G', 'I', 'F', '8', '7', 'a'};
    static constexpr unsigned char kGif89a[] = {'G', 'I', 'F', '8', '9', 'a'};
    return starts_with(bytes, kGif87a, sizeof(kGif87a)) ||
           starts_with(bytes, kGif89a, sizeof(kGif89a));
}

std::uint32_t read_be32(const std::vector<std::uint8_t>& bytes, std::size_t pos) {
    return (static_cast<std::uint32_t>(bytes[pos]) << 24) |
           (static_cast<std::uint32_t>(bytes[pos + 1]) << 16) |
           (static_cast<std::uint32_t>(bytes[pos + 2]) << 8) |
           static_cast<std::uint32_t>(bytes[pos + 3]);
}

// Scans PNG chunks for an `acTL` animation-control chunk (APNG detection,
// research Decision 2). acTL always precedes IDAT, so scanning stops there.
// Truncated files are left for the decoder, which reports the corruption.
bool png_has_animation_chunk(const std::vector<std::uint8_t>& bytes) {
    std::size_t pos = 8; // past the PNG signature (validated by the caller)
    while (pos + 12 <= bytes.size()) {
        const std::uint32_t length = read_be32(bytes, pos);
        const std::string type{static_cast<char>(bytes[pos + 4]), static_cast<char>(bytes[pos + 5]),
                               static_cast<char>(bytes[pos + 6]),
                               static_cast<char>(bytes[pos + 7])};
        if (type == "acTL") {
            return true;
        }
        if (type == "IDAT" || type == "IEND") {
            return false;
        }
        pos += 12 + length;
    }
    return false;
}

} // namespace

const char* to_string(ImageFormat format) {
    switch (format) {
    case ImageFormat::Png:
        return "png";
    case ImageFormat::Jpeg:
        return "jpeg";
    case ImageFormat::Bmp:
        return "bmp";
    }
    return "unknown";
}

std::vector<Diagnostic> load_image(const std::string& path, LoadedImage& image) {
    static constexpr unsigned char kPngMagic[] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    static constexpr unsigned char kJpegMagic[] = {0xFF, 0xD8, 0xFF};
    static constexpr unsigned char kBmpMagic[] = {'B', 'M'};

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        // Distinguish the two common causes without relying on errno being set
        // by the stream layer.
        std::error_code ec;
        const bool exists = std::filesystem::exists(path, ec);
        const std::string reason = exists ? "file exists but is not readable" : "no such file";
        return {failure("cannot read image file '" + path + "': " + reason)};
    }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),
                                          std::istreambuf_iterator<char>());

    if (is_animated_gif(bytes)) {
        return {
            failure("'" + path + "' is animated or multi-frame; v1 supports static images only")};
    }

    ImageFormat format{ImageFormat::Png};
    if (starts_with(bytes, kPngMagic, sizeof(kPngMagic))) {
        if (png_has_animation_chunk(bytes)) {
            return {failure("'" + path +
                            "' is animated or multi-frame; v1 supports static images only")};
        }
        format = ImageFormat::Png;
    } else if (starts_with(bytes, kJpegMagic, sizeof(kJpegMagic))) {
        format = ImageFormat::Jpeg;
    } else if (starts_with(bytes, kBmpMagic, sizeof(kBmpMagic))) {
        format = ImageFormat::Bmp;
    } else {
        return {failure("unsupported image format for '" + path +
                        "'; supported formats: PNG, JPEG, BMP")};
    }

    // Dimensions are validated before the full decode (research Decision 5).
    int width = 0;
    int height = 0;
    int channels_in_file = 0;
    if (stbi_info_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height,
                              &channels_in_file) == 0) {
        return {failure("cannot decode image file '" + path +
                        "': " + std::string(stbi_failure_reason()))};
    }
    if (width > kMaxDimension || height > kMaxDimension) {
        return {failure("image '" + path + "' has dimensions " + std::to_string(width) + "x" +
                        std::to_string(height) + " which exceed the " +
                        std::to_string(kMaxDimension) + "x" + std::to_string(kMaxDimension) +
                        " limit")};
    }

    stbi_uc* decoded = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width,
                                             &height, &channels_in_file, 4 /* RGBA */);
    if (decoded == nullptr) {
        return {failure("cannot decode image file '" + path +
                        "': " + std::string(stbi_failure_reason()))};
    }

    LoadedImage result;
    result.format = format;
    result.width_px = width;
    result.height_px = height;
    result.has_alpha = (channels_in_file == 2 || channels_in_file == 4);
    result.pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);

    // Composite source alpha onto the black letterbox background so the
    // pipeline is opaque from here on (research Decision 4).
    const std::size_t pixel_count =
        static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    for (std::size_t i = 0; i < pixel_count; ++i) {
        const int alpha = decoded[i * 4 + 3];
        for (int channel = 0; channel < 3; ++channel) {
            result.pixels[i * 3 + static_cast<std::size_t>(channel)] = static_cast<std::uint8_t>(
                (decoded[i * 4 + static_cast<std::size_t>(channel)] * alpha + 127) / 255);
        }
    }
    stbi_image_free(decoded);

    image = std::move(result);
    return {};
}

} // namespace ledart::generator
