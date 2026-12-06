# Quickstart: Validate Image-to-App Generator V1

## Prerequisites

- Feature 001 build environment (Linux, CMake, C++17 compiler, SDL2, Catch2 available to the
  build) — see `specs/001-hub75-cpp-visualizer/quickstart.md`.
- A static test image in PNG, JPEG, or BMP format (fixtures are provided under
  `tests/fixtures/images/`).

## 1) Configure and build

From repository root:

```bash
cmake -S . -B build
cmake --build build
```

Expected outcome:

- Build completes successfully, including the new `ledart generate` subcommand.

## 2) Generate an application from an image

```bash
./build/bin/ledart generate --image tests/fixtures/images/sample.png --out build/generated-app --profile v1-baseline
```

Expected outcome:

- Exit code `0`; stdout reports detected format, original dimensions, fitted placement, and the
  three written files (`main.cpp`, `image_data.hpp`, `README.md`).
- Re-running the same command produces byte-identical files (determinism check: `diff -r` against
  a second output directory).

## 3) Run the generated application in the simulator

```bash
./build/bin/ledart run --target simulator --source build/generated-app --entry main.cpp --profile v1-baseline
```

Expected outcome:

- Virtual HUB75 panel window shows the letterboxed image on a black 64x32 panel.
- For headless validation (CI), set `SDL_VIDEODRIVER=dummy` and add `--frames 5`; the run ends by
  itself with exit code `0`.

## 4) Run the generated application on baseline hardware

```bash
./build/bin/ledart run --target hardware-baseline --source build/generated-app --entry main.cpp --profile v1-baseline
```

Expected outcome:

- Same application logic builds for the baseline controller target and displays the image on the
  physical HUB75 panel (see `docs/hardware/baseline-deployment.md` from feature 001 for the
  firmware deployment path).

## 5) Verify input validation behavior

```bash
./build/bin/ledart generate --image tests/fixtures/images/animated.gif --out build/should-not-exist --profile v1-baseline
./build/bin/ledart generate --image tests/fixtures/images/corrupt.png --out build/should-not-exist --profile v1-baseline
```

Expected outcome:

- Both commands exit non-zero with actionable stderr diagnostics and write no project files.

## 6) Run automated tests

```bash
ctest --test-dir build --output-on-failure
```

Expected outcome:

- Unit tests for image loading, fit computation, quantization, and determinism pass.
- Integration tests that generate, build, and run a generated app in the simulator pass.

## Validation Notes

- Command behavior and error semantics: `contracts/cli-generate-contract.md`.
- Generated project structure and app contract: `contracts/generated-app-contract.md`.
- Entities and state transitions: `data-model.md`.
- Feature 001 CLI/app contracts reused here:
  `specs/001-hub75-cpp-visualizer/contracts/cli-contract.md` and
  `specs/001-hub75-cpp-visualizer/contracts/profile-contract.md`.
