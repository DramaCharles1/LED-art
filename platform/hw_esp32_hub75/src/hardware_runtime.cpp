#include "hardware_runtime.hpp"

#include "profile_validator.hpp"

#include <utility>

namespace ledart {

HardwareRuntime::HardwareRuntime(Hub75Driver& driver) : driver_(driver) {}

HardwareRuntime::~HardwareRuntime() {
    HardwareRuntime::stop(); // this class's own stop(); a derived class is already destroyed
}

bool HardwareRuntime::start(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) {
    stop();

    const ProfileValidationResult validation = validate_board_profile(profile);
    if (!validation.valid()) {
        for (Diagnostic diagnostic : validation.diagnostics) {
            diagnostic.target = name();
            diagnostics.push_back(std::move(diagnostic));
        }
        return false;
    }

    if (!driver_.begin(profile, diagnostics)) {
        return false;
    }
    started_ = true;
    return true;
}

PresentResult HardwareRuntime::present(const Canvas& canvas) {
    if (!started_) {
        return PresentResult::QuitRequested;
    }
    driver_.show(canvas);
    return PresentResult::Continue;
}

void HardwareRuntime::stop() {
    if (started_) {
        driver_.end();
        started_ = false;
    }
}

} // namespace ledart
