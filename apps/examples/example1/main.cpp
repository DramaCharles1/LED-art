#include "ledart_app.hpp"

#include <cstdint>

// Scrolling rainbow: the whole panel changes color every frame.

namespace {

ledart::Rgb rgb(int r, int g, int b) {
    return ledart::Rgb{static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g),
                       static_cast<std::uint8_t>(b)};
}

// Maps 0..255 onto a color wheel that fades red -> green -> blue -> red.
ledart::Rgb wheel(int position) {
    position = ((position % 256) + 256) % 256;
    if (position < 85) {
        return rgb(255 - position * 3, position * 3, 0);
    }
    if (position < 170) {
        position -= 85;
        return rgb(0, 255 - position * 3, position * 3);
    }
    position -= 170;
    return rgb(position * 3, 0, 255 - position * 3);
}

} // namespace

extern "C" void ledart_app_setup(ledart::Canvas& canvas) {
    canvas.clear();
}

extern "C" void ledart_app_frame(ledart::Canvas& canvas, std::uint64_t frame) {
    const int shift = static_cast<int>(frame % 256) * 3;
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            canvas.set_pixel(x, y, wheel(x * 4 + y * 2 + shift));
        }
    }
}
