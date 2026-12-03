#pragma once

#include "hub75_driver.hpp"
#include "platform_runtime.hpp"

namespace ledart {

// Hardware adapter for the shared run pipeline: it presents canvases through a `Hub75Driver`.
// It accepts only the v1 baseline board profile, so a run never drives a panel the profile does
// not describe (specs/001-hub75-cpp-visualizer/contracts/profile-contract.md).
class HardwareRuntime : public PlatformRuntime {
public:
    explicit HardwareRuntime(Hub75Driver& driver);
    ~HardwareRuntime() override;
    HardwareRuntime(const HardwareRuntime&) = delete;
    HardwareRuntime& operator=(const HardwareRuntime&) = delete;

    const char* name() const override { return "hardware-baseline"; }

    // Rejects any profile that differs from the baseline (diagnostics name each mismatching
    // field) before the driver is touched.
    bool start(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) override;

    // The panel has no window events, so a presented frame always continues the run.
    PresentResult present(const Canvas& canvas) override;

    void stop() override;

    bool running() const { return started_; }

private:
    Hub75Driver& driver_;
    bool started_{false};
};

} // namespace ledart
