#pragma once

#include "platform_runtime.hpp"

#include <cstdint>
#include <string>

// Forward declarations keep SDL headers out of every includer.
struct SDL_Window;
struct SDL_Renderer;

namespace ledart {

struct SimulatorConfig {
    int pixel_scale{12}; // window pixels per LED
    std::string window_title{"LED Art simulator"};
};

// Desktop simulator adapter: shows the canvas as a grid of square LED cells in an SDL2 window.
//
// Documented simplification (constitution principle I): the simulator displays whole frames with
// full 8-bit color. It does not emulate HUB75 scan multiplexing, PWM bit-planes, or panel refresh
// timing, so brightness and flicker behavior can differ from a physical panel.
//
// Set SDL_VIDEODRIVER=dummy to run without a display (CI, validation scripts).
class SimulatorRuntime : public PlatformRuntime {
public:
    explicit SimulatorRuntime(SimulatorConfig config = {});
    ~SimulatorRuntime() override;
    SimulatorRuntime(const SimulatorRuntime&) = delete;
    SimulatorRuntime& operator=(const SimulatorRuntime&) = delete;

    const char* name() const override { return "simulator"; }
    bool start(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) override;
    PresentResult present(const Canvas& canvas) override;
    void stop() override;

    bool running() const { return window_ != nullptr; }

    // Frames shown since the last start().
    std::uint64_t frames_presented() const { return frames_presented_; }

private:
    SimulatorConfig config_;
    SDL_Window* window_{nullptr};
    SDL_Renderer* renderer_{nullptr};
    std::uint64_t frames_presented_{0};
};

} // namespace ledart
