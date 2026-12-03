# Phase 0 Research: HUB75 C++ LED Visualizer V1

## Decision 1: Use C++17 as the shared application logic language
- Decision: Implement all app logic in C++17 for both simulator and hardware targets.
- Rationale: Aligns with feature requirement that the same application-level code runs in both
  environments and keeps portability straightforward.
- Alternatives considered:
  - C++20: richer features but unnecessary for v1 and can increase toolchain friction.
  - Mixed-language stack (for example JS/Python for simulator): rejected due to code divergence risk.

## Decision 2: Use CMake as the single build system
- Decision: Use one CMake-based build flow for simulator and shared core; keep hardware integration
  in the same project structure.
- Rationale: A single build entry point reduces maintenance overhead and supports consistent targets.
- Alternatives considered:
  - Separate build systems (Desktop + PlatformIO/Arduino only): rejected due to drift risk.
  - Makefiles only: rejected due to weaker cross-platform maintainability.

## Decision 3: Use SDL2 for desktop simulator rendering
- Decision: Render the virtual HUB75 panel in an SDL2 window.
- Rationale: SDL2 is mature, lightweight, and sufficient for pixel-buffer visualization in v1.
- Alternatives considered:
  - OpenGL abstraction frameworks: rejected as unnecessary complexity for v1.
  - Browser/Web stack: rejected due to cross-language overhead.

## Decision 4: Use one baseline hardware adapter (ESP32 + HUB75)
- Decision: Build one hardware adapter for the baseline controller/panel pair defined in spec.
- Rationale: Matches v1 scope limits and keeps delivery focused on a validated path.
- Alternatives considered:
  - Multi-board support in v1: rejected due to scope expansion and testing burden.
  - Generic hardware abstraction first: rejected as premature for initial release.

## Decision 5: Use a mature ESP32 HUB75 driver library
- Decision: Use a mature ESP32 HUB75 matrix driver (for example, I2S DMA-based matrix panel driver)
  behind the hardware adapter boundary.
- Rationale: Reduces low-level bring-up risk and accelerates parity testing.
- Alternatives considered:
  - Custom driver implementation: rejected for v1 due to high complexity and risk.
  - Less established libraries: rejected due to weaker maintenance confidence.

## Decision 6: Use Catch2 for unit tests and manual parity sign-off for v1
- Decision: Use Catch2 for shared-core automated unit tests; keep parity acceptance as manual
  sign-off by the single operator as clarified in the spec.
- Rationale: Satisfies constitution test requirements while respecting simple v1 constraints.
- Alternatives considered:
  - GoogleTest: acceptable but not selected to keep setup minimal.
  - Fully automated image-diff parity in v1: rejected as higher complexity than required.

## Decision 7: Keep code quality checks lightweight but CI-enforced in v1
- Decision: Enforce formatting and static-analysis checks in CI as required merge gates, while
  keeping the tooling scope minimal and implementation-focused.
- Rationale: Meets clarified governance requirements without broadening v1 into a heavyweight toolchain initiative.
- Alternatives considered:
  - Formatting-only checks: rejected because clarified requirements now require static-analysis gating.
  - Broad multi-tool quality suite: rejected as unnecessary for v1 delivery.

## Decision 8: Enforce required CI quality gates on all pull requests
- Decision: Require all pull requests to be merge-blocked unless required CI quality gates are
  present and passing: `example-validation`, formatting check, static-analysis check,
  simulator build/test, and controller-board build/test.
- Rationale: Satisfies clarified governance and constitution constraints by enforcing merge
  blocking uniformly across all code changes.
- Alternatives considered:
  - Release-label-only enforcement: rejected because non-release pull requests would not be
    constitution-compliant.
  - Enforce status checks only by convention (no branch policy): rejected due to weak compliance.

## Clarification Resolution Summary
All technical context unknowns are resolved for planning scope:
- Language, build, simulator, hardware adapter, testing, and formatting strategy are selected.
- Baseline hardware scope and configuration constraints are fixed by prior clarify decisions.
- Pull-request CI gate policy and required quality gate set are explicitly selected.
