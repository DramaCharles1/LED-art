---

description: "Task list for implementing example app validation done-gate with explicit visual checks"
---

# Tasks: Example App Validation

**Input**: Design documents from `specs/002-example-app-validation/`

**Prerequisites**: `plan.md` (required), `spec.md` (required), `research.md`, `data-model.md`, `contracts/`, `quickstart.md`

**Tests**: Test tasks are included because the feature explicitly requires validation before work is considered done.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested independently.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Story label for user story phases (`[US1]`, `[US2]`, `[US3]`)
- Each task includes an exact file path

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Establish baseline directories and executable validation scaffolding.

- [ ] T001 Create validation directories in `examples/example-01/`, `examples/example-02/`, `docs/manual/`, `docs/validation/`, `scripts/validation/`, and `tests/integration/`
- [ ] T002 Create executable script placeholders in `scripts/validation/validate_example01.sh`, `scripts/validation/validate_example02.sh`, and `scripts/validation/validate_done_gate.sh`
- [ ] T003 [P] Create validation data templates in `docs/validation/example-catalog.md` and `docs/validation/done-criteria-record-template.md`
- [ ] T004 [P] Create integration test file skeletons in `tests/integration/test_example01_simulator.sh`, `tests/integration/test_example02_simulator.sh`, and `tests/integration/test_done_gate_validation.sh`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Implement shared validation semantics required by all user stories.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [ ] T005 Implement canonical workflow in `docs/validation/validation-workflow.md` aligned to `scripts/validation/validate_example01.sh`, `scripts/validation/validate_example02.sh`, and `scripts/validation/validate_done_gate.sh`
- [ ] T006 Implement done-gate policy in `docs/validation/done-gate-policy.md` enforcing blocked status unless both examples pass compile, run, content, timing, and loop checks
- [ ] T007 [P] Implement validation record schema in `docs/validation/validation-run-recording.md` quoting constraints verbatim: "A run can be `passed` only when both example results pass compile and run checks.", "`run_status` cannot be `passed` if `compile_status` is `failed`.", "`run_status` cannot be `passed` unless `content_check_status`, `timing_check_status`, and `loop_check_status` are all `passed`.", "Any failed status MUST provide actionable `failure_message`.", and "Failed visual checks MUST set `failed_check_category` and `failed_checkpoint`."
- [ ] T008 [P] Implement command reference in `docs/validation/validation-commands.md` with exact quickstart commands and expected outputs for `content`, `timing`, and `loop` checks
- [ ] T009 Implement failure output contract in `docs/validation/failure-report-template.md` requiring `example identifier`, `failed step`, `failed visual category`, `failed checkpoint`, and actionable message

**Checkpoint**: Foundation is complete; story implementation can begin.

---

## Phase 3: User Story 1 - Run Example App 1 in Simulator (Priority: P1) MVP

**Goal**: Example 1 compiles and runs in simulator with explicit visual-check pass/fail.

**Independent Test**: Running `scripts/validation/validate_example01.sh --phase compile`, `--phase run`, and `--phase visual-checks` passes all checkpoints.

### Tests for User Story 1

- [ ] T010 [P] [US1] Implement compile/run integration test for Example 1 in `tests/integration/test_example01_simulator.sh`
- [ ] T011 [P] [US1] Implement visual-check integration test for Example 1 content/timing/loop in `tests/integration/test_example01_simulator.sh`

### Implementation for User Story 1

- [ ] T012 [US1] Implement Example 1 compile phase logic in `scripts/validation/validate_example01.sh`
- [ ] T013 [US1] Implement Example 1 run phase logic in `scripts/validation/validate_example01.sh`
- [ ] T014 [US1] Implement Example 1 visual-check phase logic with `content`, `timing`, and `loop` category outputs in `scripts/validation/validate_example01.sh`
- [ ] T015 [US1] Document Example 1 compile/run/visual checks and checkpoint expectations in `docs/manual/example-01-runbook.md`
- [ ] T016 [US1] Register Example 1 source path, entry point, and checkpoint definitions in `docs/validation/example-catalog.md`

**Checkpoint**: User Story 1 is independently executable and testable.

---

## Phase 4: User Story 2 - Run Example App 2 in Simulator (Priority: P2)

**Goal**: Example 2 compiles and runs in simulator with explicit visual-check pass/fail.

**Independent Test**: Running `scripts/validation/validate_example02.sh --phase compile`, `--phase run`, and `--phase visual-checks` passes all checkpoints.

### Tests for User Story 2

- [ ] T017 [P] [US2] Implement compile/run integration test for Example 2 in `tests/integration/test_example02_simulator.sh`
- [ ] T018 [P] [US2] Implement visual-check integration test for Example 2 content/timing/loop in `tests/integration/test_example02_simulator.sh`

### Implementation for User Story 2

- [ ] T019 [US2] Implement Example 2 compile phase logic in `scripts/validation/validate_example02.sh`
- [ ] T020 [US2] Implement Example 2 run phase logic in `scripts/validation/validate_example02.sh`
- [ ] T021 [US2] Implement Example 2 visual-check phase logic with `content`, `timing`, and `loop` category outputs in `scripts/validation/validate_example02.sh`
- [ ] T022 [US2] Document Example 2 compile/run/visual checks and checkpoint expectations in `docs/manual/example-02-runbook.md`
- [ ] T023 [US2] Register Example 2 source path, entry point, and checkpoint definitions in `docs/validation/example-catalog.md`

**Checkpoint**: User Stories 1 and 2 are independently executable and testable.

---

## Phase 5: User Story 3 - Enforce Done Criteria with Example Validation (Priority: P3)

**Goal**: Done status is allowed only when both examples pass compile/run and visual category checks.

**Independent Test**: `scripts/validation/validate_done_gate.sh --record --candidate <id>` blocks when any required check fails and returns pass only when all required checks pass.

### Tests for User Story 3

- [ ] T024 [P] [US3] Implement integration test for "one example fails -> done blocked" in `tests/integration/test_done_gate_validation.sh`
- [ ] T025 [P] [US3] Implement integration test for "both examples pass -> done eligible" in `tests/integration/test_done_gate_validation.sh`

### Implementation for User Story 3

- [ ] T026 [US3] Implement done-gate orchestration script in `scripts/validation/validate_done_gate.sh` calling both example validators and enforcing pass/fail contract
- [ ] T027 [US3] Implement failure aggregation output with `failed_step`, `failed_check_category`, and `failed_checkpoint` fields in `scripts/validation/validate_done_gate.sh`
- [ ] T028 [US3] Implement done criteria record write-out in `scripts/validation/validate_done_gate.sh` with `candidate_ref`, `validation_run_id`, and `done_status`
- [ ] T029 [US3] Update quickstart validation sequence with executable command flow in `specs/002-example-app-validation/quickstart.md`
- [ ] T030 [US3] Document operator completion procedure in `docs/manual/done-validation-runbook.md`

**Checkpoint**: Done-gate enforcement is independently executable and testable.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Final consistency, governance alignment, and repeatability checks.

- [ ] T031 [P] Cross-check manual coverage against `contracts/documentation-contract.md` in `docs/manual/README.md`
- [ ] T032 Reconcile contract/data-model terminology across `docs/validation/`, `specs/002-example-app-validation/contracts/`, and `specs/002-example-app-validation/data-model.md`
- [ ] T033 Execute end-to-end quickstart flow and record evidence in `docs/validation/quickstart-validation-report.md`
- [ ] T034 [P] Add release checklist gate requiring both examples plus all visual categories in `docs/validation/release-checklist.md`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: no dependencies
- **Phase 2 (Foundational)**: depends on Phase 1; blocks all user stories
- **Phase 3 (US1)**: depends on Phase 2
- **Phase 4 (US2)**: depends on Phase 2; can run in parallel with Phase 3 after foundation
- **Phase 5 (US3)**: depends on Phase 3 and Phase 4 completion
- **Phase 6 (Polish)**: depends on all user stories

### User Story Dependencies

- **US1 (P1)**: starts after foundation, no dependency on US2/US3
- **US2 (P2)**: starts after foundation, no dependency on US1/US3
- **US3 (P3)**: depends on US1 and US2 outputs to enforce done-gate outcomes

### Within Each User Story

- Tests are implemented before completing script logic for that story
- Script phases (`compile`, `run`, `visual-checks`) precede final runbook updates
- Done-gate orchestration follows both example validators

### Parallel Opportunities

- Setup parallel tasks: T003, T004
- Foundational parallel tasks: T007, T008
- US1 parallel tests: T010, T011
- US2 parallel tests: T017, T018
- US3 parallel tests: T024, T025
- Polish parallel tasks: T031, T034

---

## Parallel Example: User Story 1

```bash
# Parallel test implementation for Example 1
Task: "T010 [US1] Implement compile/run integration test for Example 1 in tests/integration/test_example01_simulator.sh"
Task: "T011 [US1] Implement visual-check integration test for Example 1 content/timing/loop in tests/integration/test_example01_simulator.sh"

# Then implement script phases and documentation
Task: "T012 [US1] Implement Example 1 compile phase logic in scripts/validation/validate_example01.sh"
Task: "T013 [US1] Implement Example 1 run phase logic in scripts/validation/validate_example01.sh"
Task: "T014 [US1] Implement Example 1 visual-check phase logic in scripts/validation/validate_example01.sh"
```

---

## Parallel Example: User Story 2

```bash
# Parallel test implementation for Example 2
Task: "T017 [US2] Implement compile/run integration test for Example 2 in tests/integration/test_example02_simulator.sh"
Task: "T018 [US2] Implement visual-check integration test for Example 2 content/timing/loop in tests/integration/test_example02_simulator.sh"

# Then implement script phases and documentation
Task: "T019 [US2] Implement Example 2 compile phase logic in scripts/validation/validate_example02.sh"
Task: "T020 [US2] Implement Example 2 run phase logic in scripts/validation/validate_example02.sh"
Task: "T021 [US2] Implement Example 2 visual-check phase logic in scripts/validation/validate_example02.sh"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 and Phase 2
2. Complete Phase 3 (US1)
3. Run Example 1 compile/run/visual checks end-to-end
4. Validate that category-level failure output is actionable

### Incremental Delivery

1. Deliver US1 executable validation path
2. Add US2 for full two-example coverage
3. Add US3 for done-gate enforcement and recording
4. Finish with cross-cutting reconciliation and quickstart evidence

### Parallel Team Strategy

1. One contributor builds foundational docs/contracts alignment
2. Two contributors implement US1 and US2 validator flows in parallel after foundation
3. One contributor integrates done-gate orchestration and final polish

---

## Notes

- All tasks follow required checklist format with ID, optional `[P]`, optional `[USx]`, and explicit file path.
- User stories remain independently executable and testable.
- Done-gate enforcement requires both examples to pass compile/run and visual category checks before completion.
