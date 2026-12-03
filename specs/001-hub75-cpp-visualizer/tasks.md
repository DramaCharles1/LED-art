# Tasks: HUB75 C++ LED Visualizer V1

**Input**: Design documents from `specs/001-hub75-cpp-visualizer/`
**Prerequisites**: `plan.md` (required), `spec.md` (required), `research.md`, `data-model.md`, `contracts/`, `quickstart.md`

**Tests**: Automated tests are required by `FR-009` and constitution testing principles.

**Organization**: Tasks are grouped by user story to allow independent implementation and validation.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Initialize repository structure, build graph, and base workflow assets.

- [X] T001 Create project directories in `apps/demo/`, `apps/examples/example1/`, `apps/examples/example2/`, `src/cli/`, `core/include/`, `core/src/`, `platform/sim_sdl2/include/`, `platform/sim_sdl2/src/`, `platform/hw_esp32_hub75/include/`, `platform/hw_esp32_hub75/src/`, `tests/unit/`, `tests/parity/`, `scripts/validation/`, `docs/hardware/`, `docs/manual/`, and `docs/validation/`.
- [X] T002 Create root build and dependency wiring in `CMakeLists.txt` and `cmake/Dependencies.cmake` for C++17, SDL2, and Catch2.
- [X] T003 [P] Configure code formatting in `.clang-format` and `scripts/dev/format.sh`.
- [X] T004 [P] Create baseline repository documentation in `README.md` and `docs/architecture.md` covering shared core + adapter model.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Implement shared domain entities, validation primitives, and CLI command shell used by all stories.

**CRITICAL**: No user story work begins until this phase is complete.

- [X] T005 Implement `Application Source Package` model in `core/include/application_source_package.hpp` and `core/src/application_source_package.cpp` with validation rules quoted verbatim: `entry_file MUST exist under source_root.` and `build_profile MUST be one of supported v1 target values.`
- [X] T006 Implement `Board Profile` model in `core/include/board_profile.hpp` and `core/src/board_profile.cpp` with validation rules quoted verbatim: `Values MUST match baseline panel/controller profile in v1.` and `Any non-matching dimension/configuration MUST be rejected.`
- [X] T007 [P] Implement `Run Session` model in `core/include/run_session.hpp` and `core/src/run_session.cpp` with validation rules quoted verbatim: `target MUST align with selected build_profile.` and `ended_at MUST be set when status transitions to terminal state.`
- [X] T008 [P] Implement `Parity Result` model in `core/include/parity_result.hpp` and `core/src/parity_result.cpp` with validation rules quoted verbatim: `Each reference scenario MUST have an explicit sign-off status.` and `v1 allows self-sign-off by the single operator.`
- [X] T009 [P] Implement `Pull Request Quality Gate` model in `core/include/release_pr_gate.hpp` and `core/src/release_pr_gate.cpp` with validation rules quoted verbatim: `required_gates MUST include all five required CI quality gates.`, `gate_results MUST contain one result for every entry in required_gates.`, `If overall_state is missing or failing, merge_blocked MUST be true.`, and `If overall_state is passing, merge_blocked MUST be false.`
- [X] T010 Implement profile validation service in `core/include/profile_validator.hpp` and `core/src/profile_validator.cpp` using baseline references from `specs/001-hub75-cpp-visualizer/contracts/profile-contract.md`.
- [X] T011 Implement CLI parser/dispatcher scaffold for `run`, `validate-profile`, and `parity signoff` in `src/cli/main.cpp` and `src/cli/command_dispatch.cpp`.
- [X] T012 [P] Implement shared diagnostics utilities in `core/include/diagnostics.hpp` and `core/src/diagnostics.cpp` for actionable error output.
- [X] T013 Create foundational tests in `tests/unit/test_application_source_package.cpp`, `tests/unit/test_board_profile.cpp`, `tests/unit/test_run_session.cpp`, `tests/unit/test_parity_result.cpp`, and `tests/unit/test_release_pr_gate.cpp`.

**Checkpoint**: Core entities, constraints, and command shell are ready for story development.

---

## Phase 3: User Story 1 - Run C++ Graphics in Simulator (Priority: P1) 🎯 MVP

**Goal**: Run user-provided C++ code in simulator and validate required example apps compile and run.

**Independent Test**: Run both required example apps in simulator and verify frame updates plus successful compile/run outcomes.

### Tests for User Story 1

- [X] T014 [P] [US1] Add simulator command contract tests in `tests/unit/test_cli_run_simulator.cpp` for `ledart run --target simulator --source <path> --entry <file> --profile v1-baseline`.
- [X] T015 [P] [US1] Add simulator lifecycle tests in `tests/unit/test_simulator_lifecycle.cpp` for start, stop, and rerun behavior.
- [X] T016 [US1] Add simulator integration frame-update test in `tests/parity/test_simulator_frame_updates.cpp` for sequential visual updates.
- [X] T017 [US1] Add example acceptance test in `tests/parity/test_examples_compile_and_run_simulator.cpp` validating both `apps/examples/example1/` and `apps/examples/example2/` compile and run in simulator.

### Implementation for User Story 1

- [X] T018 [P] [US1] Implement simulator runtime adapter in `platform/sim_sdl2/include/simulator_runtime.hpp` and `platform/sim_sdl2/src/simulator_runtime.cpp`.
- [X] T019 [US1] Implement simulator run command flow in `src/cli/run_simulator_command.cpp`.
- [X] T020 [US1] Implement shared build-run pipeline in `core/include/build_runner.hpp` and `core/src/build_runner.cpp` for simulator execution.
- [X] T021 [P] [US1] Create example application 1 in `apps/examples/example1/main.cpp` and usage notes in `apps/examples/example1/README.md`.
- [X] T022 [P] [US1] Create example application 2 in `apps/examples/example2/main.cpp` and usage notes in `apps/examples/example2/README.md`.
- [X] T023 [US1] Implement example validation script in `scripts/validation/validate_examples_simulator.sh` to compile/run both examples and fail on any error.
- [X] T024 [US1] Implement run lifecycle management in `src/cli/run_lifecycle.cpp` and `core/src/run_session_manager.cpp`.

**Checkpoint**: Simulator workflow and required example app done-gate are functional.

---

## Phase 4: User Story 2 - Reuse the Same App Code on Hardware (Priority: P2)

**Goal**: Reuse the same app-level code on baseline hardware with parity sign-off workflow.

**Independent Test**: Run simulator-validated app on hardware-baseline and record parity sign-off outcome.

### Tests for User Story 2

- [X] T025 [P] [US2] Add hardware run command tests in `tests/unit/test_cli_run_hardware.cpp` for `ledart run --target hardware-baseline --source <path> --entry <file> --profile v1-baseline`.
- [X] T026 [US2] Add profile mismatch rejection tests in `tests/unit/test_profile_mismatch_rejection.cpp` for blocked non-baseline configuration.
- [X] T027 [US2] Add parity sign-off flow tests in `tests/parity/test_parity_signoff_workflow.cpp` for accepted/rejected outcomes.
- [X] T028 [US2] Add reference scenario-set contract tests in `tests/parity/test_reference_scenarios_catalog.cpp` validating scenario IDs and sign-off requirements.

### Implementation for User Story 2

- [X] T029 [P] [US2] Implement hardware runtime adapter in `platform/hw_esp32_hub75/include/hardware_runtime.hpp` and `platform/hw_esp32_hub75/src/hardware_runtime.cpp`.
- [X] T030 [US2] Implement hardware run command flow in `src/cli/run_hardware_command.cpp` reusing shared build runner.
- [X] T031 [US2] Implement `validate-profile` command in `src/cli/validate_profile_command.cpp` with baseline-only enforcement.
- [X] T032 [US2] Implement parity sign-off command and persistence in `src/cli/parity_signoff_command.cpp` and `core/src/parity_store.cpp`.
- [X] T033 [US2] Create parity scenario catalog in `docs/hardware/parity-reference-scenarios.md` and reviewer checklist in `docs/hardware/parity-checklist.md`.
- [X] T034 [US2] Add baseline hardware deployment guide in `docs/hardware/baseline-deployment.md` aligned with `contracts/profile-contract.md`.

**Checkpoint**: Hardware baseline reuse and parity sign-off process are independently validated.

---

## Phase 5: User Story 3 - Understand Build/Run Failures Quickly (Priority: P3)

**Goal**: Provide actionable build/run feedback, complete onboarding docs, and enforce all-PR merge gates.

**Independent Test**: Invalid code shows actionable errors, corrected rerun succeeds, and pull requests remain blocked when any required quality gate is missing or failing.

### Tests for User Story 3

- [ ] T035 [P] [US3] Add invalid-source diagnostics tests in `tests/unit/test_invalid_source_feedback.cpp` ensuring no false-success state.
- [ ] T036 [P] [US3] Add retry-after-fix tests in `tests/unit/test_retry_after_fix.cpp` validating recovery behavior.
- [ ] T037 [US3] Add CLI stderr contract tests in `tests/unit/test_cli_error_output.cpp` for actionable reason, target context, and phase context.
- [ ] T038 [US3] Add pull-request quality gate policy tests in `tests/unit/test_release_pr_merge_gate.cpp` for required gate aggregation with `missing`, `failing`, and `passing` outcomes.

### Implementation for User Story 3

- [ ] T039 [US3] Implement error translation layer in `core/include/error_translator.hpp` and `core/src/error_translator.cpp`.
- [ ] T040 [US3] Implement run-failure output formatting in `src/cli/run_output_formatter.cpp` and integrate in `src/cli/command_dispatch.cpp`.
- [ ] T041 [US3] Implement pull-request quality gate evaluator in `core/include/release_pr_gate_evaluator.hpp` and `core/src/release_pr_gate_evaluator.cpp`.
- [ ] T042 [US3] Implement merge-gate check script in `scripts/validation/check_release_pr_gate.sh` enforcing all required CI quality gates for all pull requests.
- [ ] T043 [US3] Add CI workflows for required quality gates in `.github/workflows/example-validation.yml` and `.github/workflows/ci.yml` publishing gate results for all pull requests.
- [ ] T044 [US3] Author v1 manual in `docs/manual/v1-user-manual.md` covering project purpose, simulator usage, hardware deployment, and release-gate policy.
- [ ] T045 [US3] Add onboarding walkthrough in `docs/manual/example-workflows.md` for both required example applications.

**Checkpoint**: Failure UX, onboarding docs, and all-PR merge gating are complete.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Final end-to-end validation, policy evidence, and release readiness checks.

- [ ] T046 [P] Add done-gate aggregate checker in `scripts/validation/check_release_done_gate.sh` validating manual presence and example compile/run success.
- [ ] T047 [P] Add CI workflow integration and protections documentation in `.github/workflows/ci.yml` and `docs/validation/merge-gate-policy.md`.
- [ ] T048 Run quickstart verification from `specs/001-hub75-cpp-visualizer/quickstart.md` and record outputs in `docs/validation/quickstart-validation-report.md`.
- [ ] T049 Capture pull-request gate evidence template and sample record in `docs/validation/pull-request-gate-evidence.md`.
- [ ] T050 Verify final docs/spec/contract alignment in `README.md`, `docs/architecture.md`, `specs/001-hub75-cpp-visualizer/spec.md`, and `specs/001-hub75-cpp-visualizer/contracts/release-gate-contract.md`.

---

## Dependencies & Execution Order

### Phase Dependencies

- Setup (Phase 1): starts immediately.
- Foundational (Phase 2): depends on Setup and blocks all user stories.
- User Stories (Phases 3-5): all depend on Foundational completion.
- Polish (Phase 6): depends on completion of all user stories.

### User Story Dependencies

- US1 (P1): independent after Foundational.
- US2 (P2): depends on shared core plus simulator flow artifacts from US1 for reuse validation.
- US3 (P3): depends on shared core and CI/policy interfaces; does not block US2 execution.

### Story Completion Order

1. US1 (MVP simulator + required example validation)
2. US2 (hardware reuse + parity workflow)
3. US3 (diagnostics + all-PR gate + manual)

---

## Parallel Opportunities

- Phase 1: `T003` and `T004` can run in parallel.
- Phase 2: `T007`, `T008`, `T009`, and `T012` can run in parallel after `T005`/`T006`.
- US1: `T014` and `T015` can run in parallel; `T021` and `T022` can run in parallel.
- US2: `T025` and `T026` can run in parallel; `T029` can run parallel with test authoring.
- US3: `T035`, `T036`, and `T038` can run in parallel.
- Phase 6: `T046` and `T047` can run in parallel.

---

## Parallel Example: User Story 3

```bash
# Parallel test authoring for diagnostics and pull-request quality gate
Task: "T035 [US3] tests/unit/test_invalid_source_feedback.cpp"
Task: "T036 [US3] tests/unit/test_retry_after_fix.cpp"
Task: "T038 [US3] tests/unit/test_release_pr_merge_gate.cpp"

# Parallel implementation streams
Task: "T041 [US3] core/src/release_pr_gate_evaluator.cpp"
Task: "T044 [US3] docs/manual/v1-user-manual.md"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 and Phase 2.
2. Complete US1 tasks (`T014`-`T024`).
3. Validate simulator done-gate via `T017` and `T023`.
4. Demonstrate core value before expanding scope.

### Incremental Delivery

1. Deliver US1 for simulator workflow + required examples.
2. Deliver US2 for hardware portability and parity sign-off.
3. Deliver US3 for diagnostics, all-PR merge-gate enforcement, and documentation.
4. Run Polish phase for release readiness and evidence capture.

### Parallel Team Strategy

1. Team completes Setup and Foundational phases together.
2. Split by story after Foundational checkpoint:
   - Developer A: US1
   - Developer B: US2
   - Developer C: US3
3. Rejoin for cross-cutting polish and release validation.

---

## Notes

- Every task uses strict checklist format with task ID and concrete file path.
- `[P]` marks tasks that can execute concurrently in separate files.
- `[US1]`, `[US2]`, `[US3]` labels map work directly to user stories.
- Constraint-heavy model tasks quote validation rules verbatim from `data-model.md`.
