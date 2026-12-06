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

## Generated applications

Applications produced by `ledart generate` (see
`specs/002-image-to-app/quickstart.md`) deploy with the same flow. A generated project contains
`main.cpp`, `image_data.hpp`, and a `README.md`; the image pixels are embedded in `image_data.hpp`
as a compile-time `kImagePixels` array (always 64 x 32 x 3 = 6144 bytes for the v1-baseline
panel), so the controller needs no runtime file system.

```bash
./build/bin/ledart generate --image <image.png> --out <generated-app-dir> --profile v1-baseline
```

To build and flash a generated app:

1. Follow steps 1-4 of [Build and flash](#build-and-flash) above, using the generated app
   directory as the application source: add `main.cpp` as the entry file and the generated
   directory to the include path (so `image_data.hpp` resolves). No other generated file needs
   to be added to the project.
2. Validate the app in the simulator first with
   `./build/bin/ledart run --target simulator --source <generated-app-dir> --entry main.cpp
   --profile v1-baseline`; the hardware build uses the same unmodified sources.
3. After flashing, the panel shows the image once at startup and keeps it displayed (the
   generated frame hook is empty; the canvas persists between frames).

Expected visual outcome: the panel shows a static, letterboxed image exactly as in the simulator
preview - same fitted placement, black letterbox, and nearest-color mapping. Brightness and
bit-depth reduction follow the documented PWM divergence: the generator emits full RGB888 and the
hardware adapter owns the panel depth (see "Known simulator differences" in
[parity-reference-scenarios.md](parity-reference-scenarios.md)).

## Record parity

After running a reference scenario on the controller, review it with
[parity-checklist.md](parity-checklist.md) and record the sign-off as described in
[parity-reference-scenarios.md](parity-reference-scenarios.md).
