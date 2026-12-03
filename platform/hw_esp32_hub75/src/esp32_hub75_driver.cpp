#ifdef ESP_PLATFORM

#include "esp32_hub75_driver.hpp"

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

namespace ledart {

Esp32Hub75Driver::~Esp32Hub75Driver() {
    Esp32Hub75Driver::end(); // this class's own end(); a derived class is already destroyed
}

bool Esp32Hub75Driver::begin(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) {
    end();

    HUB75_I2S_CFG config(profile.width_px, profile.height_px, profile.chain_length);
    display_ = new MatrixPanel_I2S_DMA(config);
    if (!display_->begin()) {
        diagnostics.push_back(make_error(
            "run", "Cannot start the HUB75 I2S DMA driver (out of memory or invalid pin setup).",
            "hardware-baseline"));
        end();
        return false;
    }
    display_->clearScreen();
    return true;
}

void Esp32Hub75Driver::show(const Canvas& canvas) {
    if (display_ == nullptr) {
        return;
    }
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            const Rgb color = canvas.pixel(x, y);
            display_->drawPixelRGB888(x, y, color.r, color.g, color.b);
        }
    }
}

void Esp32Hub75Driver::end() {
    if (display_ != nullptr) {
        display_->clearScreen();
        delete display_;
        display_ = nullptr;
    }
}

} // namespace ledart

#endif // ESP_PLATFORM
