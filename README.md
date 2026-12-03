# LED Art

Write C++ graphics and animation code once, preview it in a desktop HUB75 simulator, and run the
same application-level code on a baseline ESP32 + HUB75 LED panel.

> **Status:** v1 is under construction. The shared core, CLI, simulator workflow
> (`ledart run --target simulator`) with both example applications, the hardware runtime and
> firmware sources, `validate-profile`, parity sign-off (`ledart parity signoff`), actionable
> build/run error output, the pull-request merge-gate workflows, the v1 manual, and the validation
> records ([docs/validation/](docs/validation/)) are in place.
> The firmware has not yet been run on a physical controller. See
> [specs/001-hub75-cpp-visualizer/tasks.md](specs/001-hub75-cpp-visualizer/tasks.md) for progress.

## How it works

Application code targets a small shared core API. Two platform adapters supply the display:

- **Simulator** (`platform/sim_sdl2`): renders a virtual HUB75 panel in an SDL2 window on Linux.
- **Hardware** (`platform/hw_esp32_hub75`): drives the baseline controller and HUB75 panel; see
  [docs/hardware/baseline-deployment.md](docs/hardware/baseline-deployment.md).

See [docs/architecture.md](docs/architecture.md) for the module layout and boundaries.

## Repository layout

| Path | Purpose |
|------|---------|
| `core/` | Shared, platform-independent logic (models, validation, build/run pipeline) |
| `platform/sim_sdl2/` | Desktop simulator adapter |
| `platform/hw_esp32_hub75/` | Baseline hardware adapter |
| `src/cli/` | `ledart` command-line entry point |
| `apps/examples/` | Two required example applications (`example1`, `example2`) |
| `apps/demo/` | Scratch space for demo applications |
| `tests/unit/`, `tests/parity/` | Catch2 unit tests and simulator/hardware parity checks |
| `scripts/` | Developer tooling (`dev/`) and validation scripts (`validation/`) |
| `docs/` | Manual, hardware guides, and validation records |
| `specs/` | Feature specifications, plans, and tasks (Speckit) |

## Prerequisites

- Linux, a C++17 compiler, and CMake 3.16 or newer
- SDL2 development libraries (for example `sudo apt install libsdl2-dev`)
- `clang-format` for formatting checks
- Catch2 v3 (found on the system, otherwise fetched automatically at configure time)

## Build

```bash
cmake -S . -B build
cmake --build build
```

Configure options:

- `-DLEDART_BUILD_SIMULATOR=OFF` skips the SDL2 simulator (and the SDL2 dependency).
- `-DLEDART_BUILD_TESTS=OFF` skips the Catch2 tests.

## Run an example in the simulator

```bash
./build/bin/ledart run --target simulator --source apps/examples/example1 --entry main.cpp --profile v1-baseline
```

The window closes on Escape, window close, or Ctrl-C. Add `--frames <n>` to stop after `n` frames,
and set `SDL_VIDEODRIVER=dummy` to run without a display. The compiler comes from `$CXX` or the
compiler the project was built with. To check both required examples at once:

```bash
scripts/validation/validate_examples_simulator.sh
```

The v1 done-gate (manual present and both examples compile and run) is
`scripts/validation/check_release_done_gate.sh`; it is what the `example-validation` CI gate runs.

An application is one C++17 entry file that includes `ledart_app.hpp` and defines
`ledart_app_frame` (and optionally `ledart_app_setup`); see
[apps/examples/example1/](apps/examples/example1/) and
[apps/examples/example2/](apps/examples/example2/).

## Formatting

```bash
scripts/dev/format.sh           # format in place
scripts/dev/format.sh --check   # verify only (used as a CI gate)
```

## Contributing

All pull requests must pass the required CI gates before merge: `example-validation`, formatting
check, static-analysis check, simulator build/test, and controller-board build/test. The `pr-gate`
job in [.github/workflows/ci.yml](.github/workflows/ci.yml) combines them; require it in branch
protection. See
[docs/validation/merge-gate-policy.md](docs/validation/merge-gate-policy.md),
[specs/001-hub75-cpp-visualizer/contracts/release-gate-contract.md](specs/001-hub75-cpp-visualizer/contracts/release-gate-contract.md)
and the [v1 manual](docs/manual/v1-user-manual.md).
