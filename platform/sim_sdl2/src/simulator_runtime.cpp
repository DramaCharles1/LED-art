#include "simulator_runtime.hpp"

#include <SDL.h>
#include <algorithm>
#include <utility>

namespace ledart {

namespace {

Diagnostic sdl_error(const std::string& what) {
    return make_error("run", what + ": " + SDL_GetError(), "simulator");
}

} // namespace

SimulatorRuntime::SimulatorRuntime(SimulatorConfig config) : config_(std::move(config)) {
    config_.pixel_scale = std::max(1, config_.pixel_scale);
}

SimulatorRuntime::~SimulatorRuntime() {
    SimulatorRuntime::stop(); // this class's own stop(); a derived class is already destroyed
}

bool SimulatorRuntime::start(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) {
    stop();

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        diagnostics.push_back(sdl_error("Cannot initialize SDL video (is a display available? Try "
                                        "SDL_VIDEODRIVER=dummy for headless runs)"));
        return false;
    }

    const int width_px = profile.width_px * profile.chain_length;
    window_ = SDL_CreateWindow(config_.window_title.c_str(), SDL_WINDOWPOS_CENTERED,
                               SDL_WINDOWPOS_CENTERED, width_px * config_.pixel_scale,
                               profile.height_px * config_.pixel_scale, SDL_WINDOW_SHOWN);
    if (window_ == nullptr) {
        diagnostics.push_back(sdl_error("Cannot create the simulator window"));
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return false;
    }

    renderer_ = SDL_CreateRenderer(window_, -1, 0);
    if (renderer_ == nullptr) {
        diagnostics.push_back(sdl_error("Cannot create the simulator renderer"));
        stop();
        return false;
    }

    frames_presented_ = 0;
    return true;
}

PresentResult SimulatorRuntime::present(const Canvas& canvas) {
    if (renderer_ == nullptr) {
        return PresentResult::QuitRequested;
    }

    PresentResult result = PresentResult::Continue;
    SDL_Event event;
    while (SDL_PollEvent(&event) != 0) {
        const bool closed = event.type == SDL_QUIT || (event.type == SDL_WINDOWEVENT &&
                                                       event.window.event == SDL_WINDOWEVENT_CLOSE);
        const bool escape = event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE;
        if (closed || escape) {
            result = PresentResult::QuitRequested;
        }
    }

    // Unlit panel background; each LED is a cell with a one-pixel gap so the grid stays visible.
    SDL_SetRenderDrawColor(renderer_, 8, 8, 8, 255);
    SDL_RenderClear(renderer_);

    const int scale = config_.pixel_scale;
    const int cell = scale > 2 ? scale - 1 : scale;
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            const Rgb color = canvas.pixel(x, y);
            SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, 255);
            const SDL_Rect rect{x * scale, y * scale, cell, cell};
            SDL_RenderFillRect(renderer_, &rect);
        }
    }
    SDL_RenderPresent(renderer_);

    ++frames_presented_;
    return result;
}

void SimulatorRuntime::stop() {
    if (renderer_ != nullptr) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
}

} // namespace ledart
