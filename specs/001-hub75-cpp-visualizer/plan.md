# Implementation Plan: HUB75 C++ LED Visualizer V1

**Branch**: `001-hub75-cpp-visualizer` | **Date**: 2026-12-03 | **Spec**: `specs/001-hub75-cpp-visualizer/spec.md`

**Input**: Feature specification from `specs/001-hub75-cpp-visualizer/spec.md`

**Note**: This template is filled in by the `/speckit-plan` command; its definition describes the execution workflow.

## Summary

Build a simple v1 LED-board visualization workflow where the same C++17 application logic runs in
both a desktop simulator and a baseline HUB75 hardware setup. Use CMake as the single build path,
SDL2 for desktop panel rendering, one ESP32/HUB75 hardware adapter for the baseline controller,
Catch2 for unit tests of shared logic, and clang-format as the sole formatting tool. Enforce v1
done-gate merge blocking for all pull requests via required passing CI quality gates:
`example-validation`, formatting check, static-analysis check, simulator build/test, and
controller-board build/test.

## Technical Context

<!--
  ACTION REQUIRED: Replace the content in this section with the technical details
  for the project. The structure here is presented in advisory capacity to guide
  the iteration process.
-->

**Language/Version**: C++17

**Primary Dependencies**: SDL2 (simulator rendering), ESP32 HUB75 driver library
(ESP32-HUB75-MatrixPanel-I2S-DMA class), Catch2 (unit testing)

**Storage**: File-based only (source files, build artifacts, optional run logs)

**Testing**: Catch2 unit tests for shared rendering/animation logic; simulator/hardware parity
verification scenarios with manual sign-off; required CI status check enforcement for
all pull requests

**Target Platform**: Linux desktop (simulator) and baseline ESP32-class controller with HUB75 panel

**Project Type**: Cross-target C++ application with shared core and platform adapters

**Performance Goals**: Meet spec success criteria including successful first simulator run in under
10 minutes for 90% of first-time users and stable visible frame updates for reference scenarios

**Constraints**: Single baseline hardware pair for v1; user-selectable board configuration MUST
match baseline panel profile; one CMake build system; clang-format only in v1; pull requests
MUST be blocked unless all required CI quality gates are passing

**Scale/Scope**: Single-user workflow, one baseline controller/panel pair, one simulator target,
one hardware target, initial reference scenario set for parity checks, and pull-request
merge-gate enforcement

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Pre-Phase-0 Gate Review (PASS):
- Principle I (HUB75 Fidelity and Hardware Parity): Plan includes explicit baseline panel profile,
  parity scenarios, and adapter separation for simulator vs hardware.
- Principle II (C++-Driven Creative Iteration): Shared C++17 application logic is first-class input
  for simulator and hardware targets.
- Principle III (Testing Is Non-Negotiable): Catch2 unit tests plus parity scenario verification are
  required outputs of implementation, with merge blocking via required CI status checks for
  pull requests.
- Principle IV (Documentation as Product Surface): Quickstart and contracts artifacts are produced in
  planning and must be kept synchronized during implementation.
- Principle V (Maintainable Engineering Quality): Single build system, clear module boundaries, and
  formatting enforcement are part of planned structure.

Post-Phase-1 Design Re-Check (PASS):
- `research.md`, `data-model.md`, `contracts/`, and `quickstart.md` preserve shared-core plus
  adapter design and do not introduce contradictory workflows.
- No constitution violations introduced; no complexity waivers required.

## Project Structure

### Documentation (this feature)

```text
specs/001-hub75-cpp-visualizer/
├── plan.md              # This file (/speckit-plan command output)
├── research.md          # Phase 0 output (/speckit-plan command)
├── data-model.md        # Phase 1 output (/speckit-plan command)
├── quickstart.md        # Phase 1 output (/speckit-plan command)
├── contracts/           # Phase 1 output (/speckit-plan command)
└── tasks.md             # Phase 2 output (/speckit-tasks command - NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
CMakeLists.txt
cmake/

apps/
├── demo/
└── examples/
  ├── example1/
  └── example2/

src/
└── cli/

core/
├── include/
└── src/

platform/
├── sim_sdl2/
│   ├── include/
│   └── src/
└── hw_esp32_hub75/
    ├── include/
    └── src/

tests/
├── unit/
└── parity/

docs/
├── hardware/
└── manual/

scripts/
└── validation/

.github/
└── workflows/
```

**Structure Decision**: Use a single C++ project with one shared `core` and two platform adapters
(`platform/sim_sdl2`, `platform/hw_esp32_hub75`) so application logic remains portable and
testable while satisfying the v1 baseline hardware constraint. Keep CLI orchestration in `src/cli`
and release-gate automation in `scripts/validation` and `.github/workflows`.

## Complexity Tracking

No constitution violations requiring justification.
