#pragma once

// Baseline controller driver. Compiled only by the ESP32 toolchain (ESP-IDF defines ESP_PLATFORM);
// the host build never includes this header.
#ifdef ESP_PLATFORM

#include "hub75_driver.hpp"

class MatrixPanel_I2S_DMA;

namespace ledart {

// Drives the baseline HUB75 panel through the ESP32-HUB75-MatrixPanel-I2S-DMA library with the
// library's default pin mapping.
class Esp32Hub75Driver : public Hub75Driver {
public:
    ~Esp32Hub75Driver() override;

    bool begin(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) override;
    void show(const Canvas& canvas) override;
    void end() override;

private:
    MatrixPanel_I2S_DMA* display_{nullptr};
};

} // namespace ledart

#endif // ESP_PLATFORM
