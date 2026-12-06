# Implementation Plan: Image-to-App Generator V1

**Branch**: `002-image-to-app` | **Date**: 2026-12-04 | **Spec**: `specs/002-image-to-app/spec.md`

**Input**: Feature specification from `specs/002-image-to-app/spec.md`

**Note**: This template is filled in by the `/speckit-plan` command; its definition describes the execution workflow.

## Summary

Add a `ledart generate` subcommand to the existing feature 001 CLI that converts a static image
(PNG/JPEG/BMP) into a complete, human-editable LED display application project. The generator loads
and validates the image, composites transparency onto a black background, scales it to fit the
64x32 v1-baseline panel preserving aspect ratio (letterbox), maps colors with nearest-color
quantization, embeds the resulting pixels as compile-time data, and emits `main.cpp`,
`image_data.hpp`, and a `README.md` that compile and run unmodified through the feature 001
simulator and hardware workflows.

## Technical Context

**Language/Version**: C++17 (shared with feature 001)

**Primary Dependencies**: stb_image + stb_image_resize2 (vendored single-header libraries, host-only
generator build); reuses feature 001 stack (CMake, SDL2 simulator, Catch2, ESP32 HUB75 adapter)

**Storage**: File-based only (generated application projects on disk; no database)

**Testing**: Catch2 unit tests for image validation, fit computation, quantization, and output
determinism; integration tests that generate, build, and run an app in the simulator; CI gates
inherited from feature 001 (including `example-validation`)

**Target Platform**: Linux development host (generator CLI); generated applications target the
Linux simulator and the ESP32 baseline controller

**Project Type**: CLI generator extension to the existing `ledart` command-line tool

**Performance Goals**: Generation of a typical image (up to 1024x1024) completes in under 10
seconds (SC-006); output is deterministic (same input image → byte-identical project files)

**Constraints**: v1-baseline profile only; PNG/JPEG/BMP input; static images only; scale-to-fit
letterbox with black background; nearest-color mapping (no dithering); pixel data embedded at
compile time (no runtime file system on controller); no new runtime dependencies on the controller

**Scale/Scope**: Single-user local workflow; one board profile; generated pixel data is always
panel-sized (64x32 RGB = 6144 bytes) so controller memory impact is bounded by design

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Pre-Phase-0 Gate Review (PASS):
- Principle I (HUB75 Fidelity and Hardware Parity): Generator targets the v1-baseline profile
  exclusively; fit policy, letterbox, and color mapping are documented; expected divergence (panel
  PWM bit-depth reduction is owned by the feature 001 hardware adapter, not the generator) is
  stated explicitly.
- Principle II (C++-Driven Creative Iteration): Generated output is a complete editable C++ app
  project that compiles and runs through the same simulator/hardware path as hand-written apps.
- Principle III (Testing Is Non-Negotiable): Unit + integration tests planned; generated apps must
  pass the feature 001 `example-validation` gate; CI merge blocking inherited from feature 001.
- Principle IV (Documentation as Product Surface): Quickstart and contract artifacts produced in
  planning; every generated project ships a README; v1 manual must gain a generation chapter.
- Principle V (Maintainable Engineering Quality): Generator logic isolated in a dedicated host-only
  library module; deterministic output; formatting/static-analysis CI gates apply.
- Third-party dependency constraint (spec FR-013): stb single-header libraries selected with
  documented justification, maintenance assessment, and target-compatibility notes (host-only
  usage).

Post-Phase-1 Design Re-Check (PASS):
- Spec FR-013 satisfied: research.md Decision 1 now records all three required dependency
  documentation elements (justification, maintenance assessment, target-compatibility notes) for
  the stb libraries.
- `research.md`, `data-model.md`, `contracts/`, and `quickstart.md` preserve the feature 001
  shared-core plus adapter design; generated apps depend only on the existing application contract
  and require no changes to `core` or `platform`.
- Documented expected divergence (generator emits RGB888; hardware adapter owns panel PWM depth)
  satisfies Principle I's explicit-divergence requirement.
- Deterministic generation, unit + integration test coverage, and inherited CI gates satisfy
  Principle III; the generated README and quickstart satisfy Principle IV.
- No constitution violations introduced; no complexity waivers required.

## Project Structure

### Documentation (this feature)

```text
specs/002-image-to-app/
├── plan.md              # This file (/speckit-plan command output)
├── research.md          # Phase 0 output (/speckit-plan command)
├── data-model.md        # Phase 1 output (/speckit-plan command)
├── quickstart.md        # Phase 1 output (/speckit-plan command)
├── contracts/           # Phase 1 output (/speckit-plan command)
└── tasks.md             # Phase 2 output (/speckit-tasks command - NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
src/
├── cli/                         # existing command dispatch; gains generate_command.{hpp,cpp}
└── generator/                   # NEW host-only generator library
    ├── include/
    │   ├── image_loader.hpp
    │   ├── fit_transform.hpp
    │   ├── quantizer.hpp
    │   └── project_writer.hpp
    └── src/

third_party/
└── stb/                         # NEW vendored stb_image.h + stb_image_resize2.h (host-only)

tests/
├── unit/generator/              # NEW unit tests for generator library
├── integration/generator/       # NEW generate -> build -> simulator-run tests
└── fixtures/images/             # NEW tiny PNG/JPEG/BMP, corrupt files, animated GIF

apps/                            # unchanged; generated projects are written to user-chosen <out>/
core/                            # unchanged (ledart_app.hpp / canvas.hpp app contract reused)
platform/                        # unchanged
docs/
├── manual/                      # gains an image-to-app chapter
└── validation/
```

**Structure Decision**: Extend the single-project feature 001 layout with a host-only
`src/generator` library consumed by the `ledart` CLI. Generated applications reuse the existing
`ledart_app.hpp`/`Canvas` application contract, so no changes to `core` or `platform` are required.
Vendored stb headers live under `third_party/stb` and are only linked into the host build.

## Complexity Tracking

No constitution violations requiring justification.
