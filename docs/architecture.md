# Architecture

LED Art uses a single C++17 project with one shared core and two platform adapters. Application
code depends only on the core, so the same code path compiles for the simulator and the baseline
hardware target.

```text
            +------------------------------+
            |  Application code (C++17)    |
            |  apps/examples/*, user apps  |
            +---------------+--------------+
                            |
                            v
            +------------------------------+
            |  core/  (platform-independent)|
            |  models, validation, build/run|
            |  pipeline, diagnostics        |
            +-------+--------------+-------+
                    |              |
          +---------v----+   +-----v--------------+
          | sim_sdl2     |   | hw_esp32_hub75     |
          | SDL2 window  |   | ESP32 HUB75 driver |
          +--------------+   +--------------------+
```

## Modules

| Module | Path | Responsibility |
|--------|------|----------------|
| Core | `core/include`, `core/src` | Domain models (source package, board profile, run session, parity result, PR quality gate), profile validation, build/run pipeline, parity sign-off store and reference scenarios, diagnostics, error translation (`error_translator`: raw compiler/runtime messages to actionable hints), PR merge-gate evaluator (`release_pr_gate_evaluator`) |
| Simulator adapter | `platform/sim_sdl2` | Frame submission and render loop for the virtual HUB75 panel (SDL2) |
| Hardware adapter | `platform/hw_esp32_hub75` | `HardwareRuntime` (host-buildable; accepts only the baseline profile) presents frames through a `Hub75Driver`; `Esp32Hub75Driver` and the firmware entry point use the ESP32 HUB75 matrix driver on the baseline controller/panel pair |
| CLI | `src/cli` | `ledart` commands: `run`, `validate-profile`, `parity signoff`; `run_output_formatter` renders failures to stderr as `error[<phase>] target=<target>: <reason>` plus a `hint:` line |

## Application API and run pipeline

Applications include `core/include/ledart_app.hpp` and define `ledart_app_frame` (required) and
`ledart_app_setup` (optional) with C linkage. They draw on a `Canvas` (a 2D RGB pixel buffer sized
from the board profile) and know nothing about the platform.

The shared pipeline (`BuildRunner` in `core/src/build_runner.cpp`) compiles the entry file into a
shared library, loads it, and calls the hooks once per frame, handing each finished canvas to a
`PlatformRuntime` adapter. `RunSessionManager` owns the run lifecycle (`created` -> `building` ->
`running` -> `completed` | `failed` | `stopped`), allows one active run at a time, and supports
rerun. The CLI (`src/cli/run_lifecycle.cpp`) wires stop signals to the pipeline.

Simulator simplification (constitution principle I): the SDL2 simulator shows whole frames at full
8-bit color. It does not emulate HUB75 scan multiplexing, PWM bit-planes, or refresh timing, so
brightness and flicker can differ from a physical panel.

## Boundaries

- Core contains no SDL2 or ESP32 includes. Platform-specific code lives only in adapters.
- Adapters are limited to platform integration: drivers, timing backends, and board I/O glue.
- The v1 scope supports one baseline controller/panel pair, selected through the `v1-baseline`
  profile. Non-matching dimensions or configuration are rejected.

## Build system

One CMake project builds the shared core, the simulator, the CLI, and the tests on the host. The
root [CMakeLists.txt](../CMakeLists.txt) adds a component only once it has its own
`CMakeLists.txt`. Third-party dependencies are declared in
[cmake/Dependencies.cmake](../cmake/Dependencies.cmake). From the ESP32 adapter the host build
compiles only `HardwareRuntime`; the ESP32 driver and firmware entry point are built with the
controller toolchain.

## Testing conventions

- Catch2 unit tests for core logic live in `tests/unit`.
- Simulator integration and simulator/hardware parity checks live in `tests/parity`. Parity
  acceptance in v1 is manual reviewer sign-off per reference scenario.
- Simulator tests use SDL's dummy video driver (`SDL_VIDEODRIVER=dummy`), so they need no display;
  pipeline tests use a recording `PlatformRuntime` double.
- Required example applications (`apps/examples/example1`, `apps/examples/example2`) must compile
  and run in the simulator; this is part of the v1 done-gate.

## Quality gates

Formatting uses `clang-format` (`scripts/dev/format.sh`). Every pull request is blocked from merge
unless all required CI gates pass: `example-validation`, formatting check, static-analysis check,
simulator build/test, and controller-board build/test. `.github/workflows/ci.yml` runs one job per
gate plus a `pr-gate` job that aggregates them with `scripts/validation/check_release_pr_gate.sh`;
branch protection requires `pr-gate`. The same rules are implemented and tested in
`release_pr_gate_evaluator`. The `example-validation` gate runs
`scripts/validation/check_release_done_gate.sh` (manual present, both examples compile and run).
Policy and evidence records are in [validation/merge-gate-policy.md](validation/merge-gate-policy.md)
and [validation/pull-request-gate-evidence.md](validation/pull-request-gate-evidence.md).

## Design references

- [specs/001-hub75-cpp-visualizer/plan.md](../specs/001-hub75-cpp-visualizer/plan.md)
- [specs/001-hub75-cpp-visualizer/research.md](../specs/001-hub75-cpp-visualizer/research.md)
- [specs/001-hub75-cpp-visualizer/data-model.md](../specs/001-hub75-cpp-visualizer/data-model.md)
