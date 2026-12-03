# LED Art v1 User Manual

LED Art lets you write C++ graphics and animation code once, preview it in a desktop HUB75
simulator, and run the same application code on the baseline ESP32 + HUB75 LED panel. This manual
covers the project's purpose, simulator use, hardware deployment, error handling, and the policy
that gates every pull request.

## Purpose

- Write an application as one C++17 entry file that draws on a canvas.
- Iterate quickly in the simulator, a window that shows a virtual HUB75 panel.
- Run the same file on the baseline hardware without changing it.

v1 supports a single baseline panel/controller pair (profile `v1-baseline`, a 64 x 32 panel with
chain length 1) and one simulator target. Any other profile is rejected.

## Install and build

Requirements: Linux, a C++17 compiler, CMake 3.16 or newer, SDL2 development libraries (for
example `sudo apt install libsdl2-dev`), and `clang-format` for formatting checks. Catch2 v3 is
found on the system or fetched at configure time.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`-DLEDART_BUILD_SIMULATOR=OFF` skips the simulator and SDL2; `-DLEDART_BUILD_TESTS=OFF` skips tests.

## Write an application

An application is one entry file that includes `ledart_app.hpp` and defines:

```cpp
#include "ledart_app.hpp"

extern "C" void ledart_app_setup(ledart::Canvas& canvas);                       // optional
extern "C" void ledart_app_frame(ledart::Canvas& canvas, std::uint64_t frame);  // required
```

`ledart_app_setup` runs once before the first frame; `ledart_app_frame` runs once per frame. Only
the entry file is compiled, and headers under the `--source` directory are on the include path.
The two required examples, [example 1](../../apps/examples/example1/) and
[example 2](../../apps/examples/example2/), are walked through in
[example-workflows.md](example-workflows.md).

## Run in the simulator

```bash
./build/bin/ledart run --target simulator --source <path> --entry <file> --profile v1-baseline
```

- `--source` is the directory holding your code and `--entry` is the entry file inside it.
- The window closes on Escape, window close, or Ctrl-C (the run ends `stopped`, exit code 0).
- `--frames <n>` ends the run after `n` frames (the run ends `completed`).
- Set `SDL_VIDEODRIVER=dummy` to run without a display, as CI does.
- The compiler is `$CXX` when set, otherwise the one the project was built with.

Check the profile at any time:

```bash
./build/bin/ledart validate-profile --profile v1-baseline
```

## Run on hardware

Run the same entry file on the baseline controller by following
[baseline-deployment.md](../hardware/baseline-deployment.md). The command

```bash
./build/bin/ledart run --target hardware-baseline --source <path> --entry <file> --profile v1-baseline
```

compiles the application and checks the profile on the host, then reports that no controller is
reachable: a host `ledart` binary has no link to a controller. Use it to catch build and profile
problems before flashing.

After running a reference scenario on both targets, review it with the
[parity checklist](../hardware/parity-checklist.md) and record the outcome with
`ledart parity signoff`; see
[parity-reference-scenarios.md](../hardware/parity-reference-scenarios.md).

## Understand failures

Failures go to standard error, one line per problem, naming the phase, the target, and the
reason. A line that can be fixed is followed by a hint:

```text
error[build] target=simulator: Compilation of 'main.cpp' failed: main.cpp:2:1: error: ...
  hint: Check for a missing ';' or an unbalanced '{', '(' or '[' at or just before the reported line.
```

| Phase | Meaning | Typical fix |
|-------|---------|-------------|
| `usage` | The command line is malformed | Check the usage text printed below the error |
| `validation` | An input was rejected (missing entry file, non-baseline profile) | Correct the named option |
| `build` | The entry file did not compile | Fix the first compiler error shown, then run again |
| `run` | The application loaded or started badly, or threw while running | Add the missing `ledart_app_frame`, or fix the exception named |

A failed run never reports success: the status line says `failed`, no frames are rendered when the
build fails, and the exit code is non-zero. After fixing the source, run the same command again;
nothing from the failed attempt carries over.

## Release-gate policy

Every pull request, to any protected branch, must pass all five required CI quality gates before
it can merge:

| Gate | What it checks |
|------|----------------|
| `example-validation` | The v1 manual is present and both required examples compile and run in the simulator |
| `formatting-check` | `scripts/dev/format.sh --check` reports no differences |
| `static-analysis-check` | The static analyzer reports no findings |
| `simulator-build-test` | The full build and test suite pass with the simulator |
| `controller-board-build-test` | The simulator-free build (shared core and hardware runtime) and its tests pass |

A gate that is missing or failing blocks the merge; there is no bypass. The `pr-gate` job in
`.github/workflows/ci.yml` combines the five results and fails unless all are passing, so require
the `pr-gate` check in branch protection. To evaluate gate states by hand:

```bash
scripts/validation/check_release_pr_gate.sh --pr 42 \
    example-validation=passing formatting-check=passing static-analysis-check=passing \
    simulator-build-test=passing controller-board-build-test=failing
```

The script prints the pull request identifier and each gate's state (`missing`, `failing`,
`passing`) and exits non-zero unless all five are passing. The rules come from
[release-gate-contract.md](../../specs/001-hub75-cpp-visualizer/contracts/release-gate-contract.md).
