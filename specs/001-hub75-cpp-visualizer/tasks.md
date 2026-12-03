# Tasks: HUB75 C++ LED Visualizer V1

**Input**: Design documents from `specs/001-hub75-cpp-visualizer/`
**Prerequisites**: `plan.md` (required), `spec.md` (required for user stories), `research.md`, `data-model.md`, `contracts/`, `quickstart.md`

**Tests**: Automated tests are required by `FR-009`; include unit and parity-focused integration coverage.

**Organization**: Tasks are grouped by user story so each story can be implemented and validated independently.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Initialize C++ project skeleton, build system, and quality baseline.

- [ ] T001 Create repository source layout in `core/include/`, `core/src/`, `platform/sim_sdl2/include/`, `platform/sim_sdl2/src/`, `platform/hw_esp32_hub75/include/`, `platform/hw_esp32_hub75/src/`, `apps/demo/`, `apps/examples/example1/`, `apps/examples/example2/`, `tests/unit/`, `tests/parity/`, and `docs/hardware/`.
- [ ] T002 Create root build configuration in `CMakeLists.txt` and `cmake/Dependencies.cmake` for C++17, SDL2, and Catch2 targets.
- [ ] T003 [P] Configure formatting rules in `.clang-format` and add a formatter helper script at `scripts/dev/format.sh`.
- [ ] T004 [P] Add top-level project documentation scaffold in `README.md` and `docs/architecture.md` aligned to simulator + hardware adapter structure.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Implement shared domain primitives and CLI contract surface required by all stories.

**CRITICAL**: Complete this phase before starting any user story work.

- [ ] T005 Implement baseline board profile types and constants in `core/include/board_profile.hpp` and `core/src/board_profile.cpp` using contract references from `specs/001-hub75-cpp-visualizer/contracts/profile-contract.md`.
- [ ] T006 Implement application source package model in `core/include/application_source_package.hpp` and `core/src/application_source_package.cpp` with validation rules quoted verbatim: `entry_file MUST exist under source_root.` and `build_profile MUST be one of supported v1 target values.`
- [ ] T007 [P] Implement run session model in `core/include/run_session.hpp` and `core/src/run_session.cpp` with validation rules quoted verbatim: `target MUST align with selected build_profile.` and `ended_at MUST be set when status transitions to terminal state.`
- [ ] T008 [P] Implement parity result model in `core/include/parity_result.hpp` and `core/src/parity_result.cpp` with validation rules quoted verbatim: `Each reference scenario MUST have an explicit sign-off status.` and `v1 allows self-sign-off by the single operator.`
- [ ] T009 Implement profile validation service in `core/include/profile_validator.hpp` and `core/src/profile_validator.cpp` with rule quoted verbatim: `Values MUST match baseline panel/controller profile in v1.` and `Any non-matching dimension/configuration MUST be rejected.`
- [ ] T010 Implement CLI command parsing and dispatch skeleton for `validate-profile`, `run`, and `parity signoff` in `src/cli/main.cpp` and `src/cli/command_dispatch.cpp`.
- [ ] T011 [P] Implement common diagnostic/error formatting utilities in `core/include/diagnostics.hpp` and `core/src/diagnostics.cpp` to satisfy actionable failure feedback requirements.
- [ ] T012 Create foundational automated tests in `tests/unit/test_board_profile.cpp`, `tests/unit/test_run_session.cpp`, and `tests/unit/test_parity_result.cpp` for domain-state and validation rules.

**Checkpoint**: Shared models, profile constraints, and command skeleton are available for story implementation.

---

## Phase 3: User Story 1 - Run C++ Graphics in Simulator (Priority: P1) 🎯 MVP

**Goal**: Accept C++ app input, build and run it in simulator, and deliver two compile-ready simulator example applications.

**Independent Test**: Load valid C++ app source, run simulator, observe frame updates, and validate both required examples compile and run in simulator.

### Tests for User Story 1

- [ ] T013 [P] [US1] Add simulator run workflow tests in `tests/unit/test_simulator_run_workflow.cpp` covering start, stop, and rerun behavior from `FR-003`.
- [ ] T014 [P] [US1] Add simulator command contract tests in `tests/unit/test_cli_run_simulator.cpp` for `ledart run --target simulator --source <path> --entry <file> --profile v1-baseline`.
- [ ] T015 [US1] Add integration test for simulator frame progression in `tests/parity/test_simulator_frame_updates.cpp` validating visible sequence updates during active run.
- [ ] T016 [US1] Add acceptance validation test for required example applications in `tests/parity/test_examples_compile_and_run_simulator.cpp` ensuring both `apps/examples/example1/` and `apps/examples/example2/` compile and run in simulator as done-gate evidence for `FR-013`.

### Implementation for User Story 1

- [ ] T017 [P] [US1] Implement simulator runtime adapter interface in `platform/sim_sdl2/include/simulator_runtime.hpp` and `platform/sim_sdl2/src/simulator_runtime.cpp` for frame submission and render loop control.
- [ ] T018 [US1] Implement simulator command execution path in `src/cli/run_simulator_command.cpp` integrating source-package loading and build invocation.
- [ ] T019 [US1] Implement app build-and-run pipeline for simulator in `core/include/build_runner.hpp` and `core/src/build_runner.cpp` using CMake-driven compile/execute flow.
- [ ] T020 [P] [US1] Create example application 1 in `apps/examples/example1/main.cpp` with documented expected visual behavior in `apps/examples/example1/README.md`.
- [ ] T021 [P] [US1] Create example application 2 in `apps/examples/example2/main.cpp` with documented expected visual behavior in `apps/examples/example2/README.md`.
- [ ] T022 [US1] Implement simulator example validation script in `scripts/validation/validate_examples_simulator.sh` that compiles and runs both example applications and returns non-zero on any failure.
- [ ] T023 [US1] Wire CLI run lifecycle controls (`start`, `stop`, `rerun`) in `src/cli/run_lifecycle.cpp` and `core/src/run_session_manager.cpp`.

**Checkpoint**: US1 delivers runnable simulator workflow and the mandatory two example apps validated for compile + run.

---

## Phase 4: User Story 2 - Reuse the Same App Code on Hardware (Priority: P2)

**Goal**: Run the same application-level C++ code on baseline hardware and record manual parity sign-off.

**Independent Test**: Take simulator-validated application, build and run on hardware-baseline target, and record parity sign-off for a reference scenario.

### Tests for User Story 2

- [ ] T024 [P] [US2] Add hardware command contract tests in `tests/unit/test_cli_run_hardware.cpp` for `ledart run --target hardware-baseline --source <path> --entry <file> --profile v1-baseline`.
- [ ] T025 [US2] Add profile mismatch rejection tests in `tests/unit/test_profile_mismatch_rejection.cpp` verifying non-baseline dimensions/configuration are blocked with actionable messages.
- [ ] T026 [US2] Add parity sign-off workflow tests in `tests/parity/test_parity_signoff_workflow.cpp` covering explicit accepted/rejected outcomes per scenario.

### Implementation for User Story 2

- [ ] T027 [P] [US2] Implement hardware adapter boundary in `platform/hw_esp32_hub75/include/hardware_runtime.hpp` and `platform/hw_esp32_hub75/src/hardware_runtime.cpp` using the shared core API.
- [ ] T028 [US2] Implement hardware run command path in `src/cli/run_hardware_command.cpp` reusing `core/src/build_runner.cpp` application-level logic.
- [ ] T029 [US2] Implement `validate-profile` command behavior in `src/cli/validate_profile_command.cpp` with baseline-only enforcement and mismatch diagnostics.
- [ ] T030 [US2] Implement parity sign-off command behavior in `src/cli/parity_signoff_command.cpp` and persistence in `core/src/parity_store.cpp`.
- [ ] T031 [US2] Add baseline hardware deployment notes and parity checklist in `docs/hardware/baseline-deployment.md` and `docs/hardware/parity-checklist.md`.

**Checkpoint**: US2 enables shared code execution across simulator/hardware and explicit parity sign-off recording.

---

## Phase 5: User Story 3 - Understand Build/Run Failures Quickly (Priority: P3)

**Goal**: Provide actionable failure diagnostics and onboarding documentation so users can recover from invalid code and complete workflows.

**Independent Test**: Trigger invalid source/build failures and confirm actionable diagnostics; verify corrected retry succeeds; verify manual enables newcomer onboarding without undocumented steps.

### Tests for User Story 3

- [ ] T032 [P] [US3] Add invalid-source failure tests in `tests/unit/test_invalid_source_feedback.cpp` to assert actionable compile diagnostics and no false-success state.
- [ ] T033 [P] [US3] Add failed-then-fixed retry tests in `tests/unit/test_retry_after_fix.cpp` for recovery path correctness.
- [ ] T034 [US3] Add CLI stderr contract tests in `tests/unit/test_cli_error_output.cpp` to verify concise actionable reason, target context, and phase context (`build` or `run`).

### Implementation for User Story 3

- [ ] T035 [US3] Implement structured error translation layer in `core/src/error_translator.cpp` and public interface in `core/include/error_translator.hpp`.
- [ ] T036 [US3] Add run-failure reporting integration in `src/cli/command_dispatch.cpp` and `src/cli/run_output_formatter.cpp`.
- [ ] T037 [US3] Author v1 user manual in `docs/manual/v1-user-manual.md` covering project purpose, simulator usage, and baseline hardware deployment workflow (required by `FR-012`).
- [ ] T038 [US3] Add onboarding walkthrough using both example applications in `docs/manual/example-workflows.md` with compile/run validation checkpoints.

**Checkpoint**: US3 provides actionable failure UX and release-ready documentation/manual coverage.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Finalize release gates, cross-story quality checks, and end-to-end verification.

- [ ] T039 [P] Add release done-gate checker in `scripts/validation/check_release_done_gate.sh` verifying presence of manual plus successful simulator compile/run validation for both examples.
- [ ] T040 [P] Add CI workflow for build, unit tests, and parity-critical checks in `.github/workflows/ci.yml`.
- [ ] T041 Run full quickstart validation from `specs/001-hub75-cpp-visualizer/quickstart.md` and record results in `docs/validation/quickstart-validation-report.md`.
- [ ] T042 Verify docs/spec consistency updates in `README.md`, `docs/architecture.md`, and `docs/manual/v1-user-manual.md` for final release readiness.

---

## Dependencies & Execution Order

### Phase Dependencies

- Setup (Phase 1): no dependencies.
- Foundational (Phase 2): depends on Setup completion; blocks all user stories.
- User Stories (Phases 3-5): depend on Foundational completion.
- Polish (Phase 6): depends on completion of desired user stories.

### User Story Dependencies

- US1 (P1): starts after Foundational; no dependency on US2/US3.
- US2 (P2): starts after Foundational; depends on shared models/CLI skeleton only.
- US3 (P3): starts after Foundational; can proceed independently from US2 once CLI/run paths exist from US1.

### Story Completion Order

1. US1 (MVP simulator path + required example apps)
2. US2 (hardware reuse + parity sign-off)
3. US3 (diagnostics + user manual)

---

## Parallel Opportunities

- Phase 1: `T003` and `T004` parallel after `T001`/`T002` start.
- Phase 2: `T007`, `T008`, and `T011` parallel after `T005`/`T006`.
- US1: `T013` + `T014` parallel; `T020` + `T021` parallel.
- US2: `T024` + `T025` parallel; `T027` can run in parallel with test authoring.
- US3: `T032` + `T033` + `T034` parallel.
- Phase 6: `T039` and `T040` parallel.

---

## Parallel Example: User Story 1

```bash
# Parallel test authoring
Task: "T013 [US1] tests/unit/test_simulator_run_workflow.cpp"
Task: "T014 [US1] tests/unit/test_cli_run_simulator.cpp"

# Parallel example app creation
Task: "T020 [US1] apps/examples/example1/main.cpp"
Task: "T021 [US1] apps/examples/example2/main.cpp"
```

---

## Implementation Strategy

### MVP First (US1 only)

1. Complete Phase 1 and Phase 2.
2. Complete US1 tasks through `T023`.
3. Validate done gate for required examples (`T016`, `T022`).
4. Demo simulator workflow.

### Incremental Delivery

1. Deliver US1 for core simulator value.
2. Add US2 for hardware portability and parity sign-off.
3. Add US3 for diagnostics and onboarding quality.
4. Finish with Phase 6 cross-cutting validation and CI gates.

### Team Parallelization

1. Pair on Foundational phase.
2. Split by story after Foundational completion:
   - Developer A: US1
   - Developer B: US2
   - Developer C: US3
3. Rejoin for Phase 6 integration and release checks.

---

## Notes

- All tasks follow strict checklist format with task ID and file path.
- `[P]` indicates tasks that can run concurrently in different files.
- `[US1]`, `[US2]`, `[US3]` provide story traceability.
- Automated tests are included because `FR-009` requires them.
