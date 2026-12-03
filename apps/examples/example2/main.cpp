#include "ledart_app.hpp"

#include <cstdint>

// Bouncing ball with a fading trail. Uses the canvas contents persisting between frames.

namespace {

// Triangle wave 0..max..0 with a period of 2 * max.
int bounce(std::uint64_t step, int max) {
    if (max <= 0) {
        return 0;
    }
    const int period = 2 * max;
    const int position = static_cast<int>(step % static_cast<std::uint64_t>(period));
    return position <= max ? position : period - position;
}

void fade(ledart::Canvas& canvas) {
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            const ledart::Rgb c = canvas.pixel(x, y);
            canvas.set_pixel(x, y,
                             ledart::Rgb{static_cast<std::uint8_t>(c.r * 3 / 4),
                                         static_cast<std::uint8_t>(c.g * 3 / 4),
                                         static_cast<std::uint8_t>(c.b * 3 / 4)});
        }
    }
}

} // namespace

extern "C" void ledart_app_setup(ledart::Canvas& canvas) {
    canvas.clear();
}

extern "C" void ledart_app_frame(ledart::Canvas& canvas, std::uint64_t frame) {
    fade(canvas);

    // The ball is 3x3; its centre stays inside the canvas. Different speeds on each axis make the
    // path sweep across the panel instead of repeating a single diagonal.
    const int x = 1 + bounce(frame, canvas.width() - 3);
    const int y = 1 + bounce(frame * 2 / 3 + 1, canvas.height() - 3);
    const ledart::Rgb ball{255, 140, 20};
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            canvas.set_pixel(x + dx, y + dy, ball);
        }
    }
}
