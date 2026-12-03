#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ledart {

struct Rgb {
    std::uint8_t r{0};
    std::uint8_t g{0};
    std::uint8_t b{0};

    friend bool operator==(const Rgb& a, const Rgb& b) {
        return a.r == b.r && a.g == b.g && a.b == b.b;
    }
    friend bool operator!=(const Rgb& a, const Rgb& b) { return !(a == b); }
};

// The pixel surface application code draws on. Both platform adapters present the same canvas:
// the simulator renders it in a window and the hardware adapter pushes it to the HUB75 driver.
// Header-only so application code compiled outside the host build sees an identical type.
class Canvas {
public:
    Canvas(int width, int height)
        : width_(width > 0 ? width : 0), height_(height > 0 ? height : 0),
          pixels_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_)) {}

    int width() const { return width_; }
    int height() const { return height_; }

    void clear(Rgb color = {}) {
        for (Rgb& pixel : pixels_) {
            pixel = color;
        }
    }

    // Writes outside the canvas are ignored so animations can run past the edges safely.
    void set_pixel(int x, int y, Rgb color) {
        if (contains(x, y)) {
            pixels_[index(x, y)] = color;
        }
    }

    // Out-of-range reads return black.
    Rgb pixel(int x, int y) const { return contains(x, y) ? pixels_[index(x, y)] : Rgb{}; }

    // Row-major, `width() * height()` entries.
    const std::vector<Rgb>& pixels() const { return pixels_; }

private:
    bool contains(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }
    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
               static_cast<std::size_t>(x);
    }

    int width_;
    int height_;
    std::vector<Rgb> pixels_;
};

} // namespace ledart
