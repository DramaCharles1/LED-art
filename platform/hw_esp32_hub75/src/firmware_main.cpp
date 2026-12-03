#ifdef ESP_PLATFORM

// Firmware entry point: runs the application's `ledart_app_setup` / `ledart_app_frame` hooks (the
// same functions the simulator calls) on the baseline controller. Build it together with the
// application entry file as described in docs/hardware/baseline-deployment.md.

#include "board_profile.hpp"
#include "esp32_hub75_driver.hpp"
#include "ledart_app.hpp"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// The setup hook is optional; a weak declaration resolves to null when the application omits it.
extern "C" __attribute__((weak)) void ledart_app_setup(ledart::Canvas& canvas);
extern "C" void ledart_app_frame(ledart::Canvas& canvas, std::uint64_t frame);

extern "C" void app_main() {
    const ledart::BoardProfile& profile = ledart::baseline_board_profile();

    ledart::Esp32Hub75Driver driver;
    std::vector<ledart::Diagnostic> diagnostics;
    if (!driver.begin(profile, diagnostics)) {
        return;
    }

    ledart::Canvas canvas(profile.width_px * profile.chain_length, profile.height_px);
    if (ledart_app_setup != nullptr) {
        ledart_app_setup(canvas);
    }

    constexpr TickType_t kFrameTicks = pdMS_TO_TICKS(33); // same default pace as the host pipeline
    for (std::uint64_t frame = 0;; ++frame) {
        ledart_app_frame(canvas, frame);
        driver.show(canvas);
        vTaskDelay(kFrameTicks);
    }
}

#endif // ESP_PLATFORM
