# Baseline Hardware Deployment

How to run the application code you validated in the simulator on the v1 baseline hardware. The
hardware and profile values come from
[contracts/profile-contract.md](../../specs/001-hub75-cpp-visualizer/contracts/profile-contract.md);
that contract wins if the two disagree.

> **Status:** the firmware sources below have been written but not yet run on a physical
> controller. Before the first sign-off, confirm the panel dimensions and pin mapping against the
> referenced parts, as the profile contract requires.

## Baseline hardware

| Item | Reference |
|------|-----------|
| Controller (ESP32-class) | `1005012196737264` |
| HUB75 panel | `1005004933061424` |
| Profile identifier | `v1-baseline` |
| Panel size | 64 x 32 pixels, chain length 1 |
| Scan mode | `1/16` |

Only this pair is supported in v1. `ledart validate-profile --profile v1-baseline` confirms the
selected profile; any other identifier is rejected, and the hardware runtime refuses to start with a
profile whose fields differ from the baseline (the error names each mismatching field).

```bash
./build/bin/ledart validate-profile --profile v1-baseline
```

## What runs on the controller

The application is the same entry file you ran in the simulator. It defines
`ledart_app_frame` (and optionally `ledart_app_setup`) using `ledart_app.hpp` and `canvas.hpp`,
which are header-only so the controller toolchain sees the same `Canvas` type as the host.

| Source | Role |
|--------|------|
| `platform/hw_esp32_hub75/src/firmware_main.cpp` | `app_main`: starts the panel, calls the setup hook once, then calls the frame hook about every 33 ms |
| `platform/hw_esp32_hub75/src/esp32_hub75_driver.cpp` | Presents the canvas through the ESP32-HUB75-MatrixPanel-I2S-DMA library with its default pin mapping |
| `core/include/` | Application API (`ledart_app.hpp`, `canvas.hpp`) and baseline profile values |

## Build and flash

1. Create an ESP-IDF project for the baseline controller and add the
   ESP32-HUB75-MatrixPanel-I2S-DMA library to it.
2. Add these sources to the project: `firmware_main.cpp`, `esp32_hub75_driver.cpp`,
   `core/src/board_profile.cpp`, `core/src/diagnostics.cpp`, and your application entry file.
3. Add `core/include/`, `platform/hw_esp32_hub75/include/`, and the application source directory to
   the include path, and build with C++17.
4. Wire the panel to the controller using the library's default HUB75 pin mapping, power the panel
   from a suitable supply, and flash the project.

The firmware entry point starts the panel with the baseline profile directly; it has no profile
option to change.

## Running through the CLI

```bash
./build/bin/ledart run --target hardware-baseline --source apps/examples/example1 \
    --entry main.cpp --profile v1-baseline
```

This command compiles the entry file with the shared build-run pipeline and presents frames through
the hardware runtime. A `ledart` binary built on the host has no link to a controller, so the run
ends with an `error[run] target=hardware-baseline` message pointing here; the build and profile
checks still run first, so compile errors and profile mismatches are reported as for the simulator.

## Record parity

After running a reference scenario on the controller, review it with
[parity-checklist.md](parity-checklist.md) and record the sign-off as described in
[parity-reference-scenarios.md](parity-reference-scenarios.md).
