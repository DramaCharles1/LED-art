---

description: "Task list for implementing example app validation done-gate with protected-branch CI enforcement and manual verification evidence"
---

# Tasks: Example App Validation

**Input**: Design documents from `specs/002-example-app-validation/`

**Prerequisites**: `plan.md` (required), `spec.md` (required), `research.md`, `data-model.md`, `contracts/`, `quickstart.md`

**Tests**: Test tasks are included because the feature specification explicitly requires validation before work is considered done.

**Organization**: Tasks are grouped by user story so each story can be implemented and tested independently.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Story label for user story phases (`[US1]`, `[US2]`, `[US3]`)
- Include exact file paths in descriptions

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Establish baseline validation, evidence, and CI file surfaces.

- [ ] T001 Create validation directories `docs/validation/`, `docs/manual/`, `scripts/validation/`, `tests/integration/`, and `artifacts/validation-evidence/`
- [ ] T002 Create script placeholders `scripts/validation/validate_example01.sh`, `scripts/validation/validate_example02.sh`, and `scripts/validation/validate_done_gate.sh`
- [ ] T003 [P] Create documentation placeholders `docs/validation/example-catalog.md`, `docs/validation/validation-workflow.md`, `docs/validation/validation-run-recording.md`, and `docs/validation/branch-protection-evidence.md`
- [ ] T004 [P] Create integration test placeholders `tests/integration/test_example01_simulator.sh`, `tests/integration/test_example02_simulator.sh`, and `tests/integration/test_done_gate_validation.sh`
- [ ] T005 [P] Create CI workflow scaffold `.github/workflows/example-validation.yml`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Define shared validation contracts, schema rules, and protected-branch enforcement evidence handling.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [ ] T006 Implement canonical validation workflow in `docs/validation/validation-workflow.md` aligned to `specs/002-example-app-validation/contracts/validation-contract.md`
- [ ] T007 Implement done-gate policy in `docs/validation/done-gate-policy.md` enforcing protected-branch merge blocking when required status check `example-validation` is failing or missing
- [ ] T008 [P] Implement validation run schema in `docs/validation/validation-run-recording.md` quoting verbatim constraints: "A run can be `passed` only when both example results pass compile and run checks.", "Failure MUST include at least one per-example failure reason.", "`run_status` cannot be `passed` if `compile_status` is `failed`.", "`run_status` cannot be `passed` unless `content_check_status`, `timing_check_status`, and `loop_check_status` are all `passed`.", "Any failed status MUST provide actionable `failure_message`.", and "Failed visual checks MUST set `failed_check_category` and `failed_checkpoint`."
- [ ] T009 [P] Implement done criteria schema in `docs/validation/done-criteria-record-spec.md` quoting verbatim constraints: "`done_status` is `eligible` only when linked validation run is `passed`.", "`done_status` is `blocked` when `required_status_check` is missing or failing for protected-branch pull requests.", "`ci_validation_command` must match `scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>`.", "`enforcement_verification_method` must be `manual-screenshot`.", and "`enforcement_evidence_path` is required for protected-branch enforcement verification records."
- [ ] T010 Implement CI and evidence contract reference in `docs/validation/ci-enforcement.md` documenting required command `scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>`, required status check `example-validation`, and manual screenshot evidence requirement
- [ ] T011 Implement failure report template in `docs/validation/failure-report-template.md` requiring `example identifier`, `failed step`, `failed visual category`, `failed checkpoint`, and actionable message

**Checkpoint**: Foundation is complete; story implementation can begin.

---

## Phase 3: User Story 1 - Run Example App 1 in Simulator (Priority: P1) MVP

**Goal**: Example 1 compiles and runs in simulator with explicit visual-check pass/fail behavior.

**Independent Test**: Running `scripts/validation/validate_example01.sh --phase compile`, `--phase run`, and `--phase visual-checks` passes all documented checkpoints.

### Tests for User Story 1

- [ ] T012 [P] [US1] Implement compile/run integration test for Example 1 in `tests/integration/test_example01_simulator.sh`
- [ ] T013 [P] [US1] Implement visual-check integration test for Example 1 (`content`, `timing`, `loop`) in `tests/integration/test_example01_simulator.sh`

### Implementation for User Story 1

- [ ] T014 [US1] Implement Example 1 compile phase logic in `scripts/validation/validate_example01.sh`
- [ ] T015 [US1] Implement Example 1 run phase logic in `scripts/validation/validate_example01.sh`
- [ ] T016 [US1] Implement Example 1 visual-check phase logic with category-level outputs in `scripts/validation/validate_example01.sh`
- [ ] T017 [US1] Document Example 1 expected checkpoints, timing tolerance, and loop behavior in `docs/manual/example-01-runbook.md`
- [ ] T018 [US1] Register Example 1 `example_id`, `name`, `source_path`, `entry_point`, and `expected_output_summary` in `docs/validation/example-catalog.md`

**Checkpoint**: User Story 1 is independently executable and testable.

---

## Phase 4: User Story 2 - Run Example App 2 in Simulator (Priority: P2)

**Goal**: Example 2 compiles and runs in simulator with explicit visual-check pass/fail behavior.

**Independent Test**: Running `scripts/validation/validate_example02.sh --phase compile`, `--phase run`, and `--phase visual-checks` passes all documented checkpoints.

### Tests for User Story 2

- [ ] T019 [P] [US2] Implement compile/run integration test for Example 2 in `tests/integration/test_example02_simulator.sh`
- [ ] T020 [P] [US2] Implement visual-check integration test for Example 2 (`content`, `timing`, `loop`) in `tests/integration/test_example02_simulator.sh`

### Implementation for User Story 2

- [ ] T021 [US2] Implement Example 2 compile phase logic in `scripts/validation/validate_example02.sh`
- [ ] T022 [US2] Implement Example 2 run phase logic in `scripts/validation/validate_example02.sh`
- [ ] T023 [US2] Implement Example 2 visual-check phase logic with category-level outputs in `scripts/validation/validate_example02.sh`
- [ ] T024 [US2] Document Example 2 expected checkpoints, timing tolerance, and loop behavior in `docs/manual/example-02-runbook.md`
- [ ] T025 [US2] Register Example 2 `example_id`, `name`, `source_path`, `entry_point`, and `expected_output_summary` in `docs/validation/example-catalog.md`

**Checkpoint**: User Stories 1 and 2 are independently executable and testable.

---

## Phase 5: User Story 3 - Enforce Done Criteria with Example Validation (Priority: P3)

**Goal**: Completion is blocked for protected-branch pull requests unless done-gate validation passes, CI reports required status check `example-validation`, and manual enforcement evidence is captured.

**Independent Test**: Running `scripts/validation/validate_done_gate.sh --record --candidate <id>` plus CI workflow execution on a protected-branch PR blocks merge when check is failing/missing and records screenshot evidence path for branch-protection enforcement.

### Tests for User Story 3

- [ ] T026 [P] [US3] Implement integration test for "one example fails -> done blocked" in `tests/integration/test_done_gate_validation.sh`
- [ ] T027 [P] [US3] Implement integration test for "both examples pass -> done eligible" in `tests/integration/test_done_gate_validation.sh`
- [ ] T028 [P] [US3] Implement CI gate test asserting required status check `example-validation` is emitted and non-passing results block protected-branch merge in `tests/integration/test_done_gate_validation.sh`
- [ ] T029 [P] [US3] Implement manual evidence-record test asserting `enforcement_verification_method` is `manual-screenshot` and `enforcement_evidence_path` is present in `tests/integration/test_done_gate_validation.sh`

### Implementation for User Story 3

- [ ] T030 [US3] Implement done-gate orchestration in `scripts/validation/validate_done_gate.sh` invoking both example validators and enforcing compile/run/visual pass contract
- [ ] T031 [US3] Implement failure aggregation output in `scripts/validation/validate_done_gate.sh` including `failed_step`, `failed_check_category`, and `failed_checkpoint`
- [ ] T032 [US3] Implement done criteria record output in `scripts/validation/validate_done_gate.sh` writing `candidate_ref`, `validation_run_id`, `required_status_check`, `enforcement_scope`, `ci_validation_command`, `enforcement_verification_method`, `enforcement_evidence_path`, and `done_status`
- [ ] T033 [US3] Implement protected-branch PR CI workflow in `.github/workflows/example-validation.yml` that runs `scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>` and reports status check `example-validation`
- [ ] T034 [US3] Document branch-protection policy and required screenshot evidence capture in `docs/validation/ci-enforcement.md`
- [ ] T035 [US3] Add operator runbook for manual repository-settings screenshot capture and storage in `docs/manual/branch-protection-evidence.md`
- [ ] T036 [US3] Update quickstart protected-branch section with evidence capture step and artifact location reference in `specs/002-example-app-validation/quickstart.md`

**Checkpoint**: Done-gate, CI merge blocking, and manual enforcement-evidence workflow are independently executable and testable.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Final consistency, governance alignment, and repeatability checks.

- [ ] T037 [P] Cross-check manual coverage against `specs/002-example-app-validation/contracts/documentation-contract.md` in `docs/manual/README.md`
- [ ] T038 Reconcile terminology and constraints across `docs/validation/`, `specs/002-example-app-validation/data-model.md`, and `specs/002-example-app-validation/contracts/validation-contract.md`
- [ ] T039 Execute end-to-end quickstart flow and capture evidence in `docs/validation/quickstart-validation-report.md`
- [ ] T040 [P] Add release checklist gate requiring both examples plus all visual categories, status check `example-validation`, and enforcement screenshot evidence in `docs/validation/release-checklist.md`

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
- **US3 (P3)**: depends on US1 and US2 outputs and introduces protected-branch CI merge enforcement plus manual evidence capture

### Within Each User Story

- Tests are implemented before completing script and workflow logic for that story
- Example validators (`compile`, `run`, `visual-checks`) precede done-gate orchestration
- CI workflow and manual evidence runbook follow done-gate orchestration

### Parallel Opportunities

- Setup parallel tasks: T003, T004, T005
- Foundational parallel tasks: T008, T009, T010
- US1 parallel tests: T012, T013
- US2 parallel tests: T019, T020
- US3 parallel tests: T026, T027, T028, T029
- Polish parallel tasks: T037, T040

---

## Parallel Example: User Story 1

```bash
# Parallel tests for User Story 1
Task: "T012 [US1] Implement compile/run integration test for Example 1 in tests/integration/test_example01_simulator.sh"
Task: "T013 [US1] Implement visual-check integration test for Example 1 in tests/integration/test_example01_simulator.sh"

# Then implement validator phases
Task: "T014 [US1] Implement Example 1 compile phase logic in scripts/validation/validate_example01.sh"
Task: "T015 [US1] Implement Example 1 run phase logic in scripts/validation/validate_example01.sh"
Task: "T016 [US1] Implement Example 1 visual-check phase logic in scripts/validation/validate_example01.sh"
```

---

## Parallel Example: User Story 3

```bash
# Parallel tests for User Story 3
Task: "T026 [US3] Implement integration test for one example failing in tests/integration/test_done_gate_validation.sh"
Task: "T027 [US3] Implement integration test for both examples passing in tests/integration/test_done_gate_validation.sh"
Task: "T028 [US3] Implement CI gate test for example-validation status check in tests/integration/test_done_gate_validation.sh"
Task: "T029 [US3] Implement manual evidence-record test in tests/integration/test_done_gate_validation.sh"

# Then implement orchestration and CI workflow
Task: "T030 [US3] Implement done-gate orchestration in scripts/validation/validate_done_gate.sh"
Task: "T033 [US3] Implement protected-branch PR CI workflow in .github/workflows/example-validation.yml"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1 and Phase 2
2. Complete Phase 3 (US1)
3. Run Example 1 compile/run/visual validation end-to-end
4. Confirm failure output is actionable for Example 1 regressions

### Incremental Delivery

1. Deliver US1 executable validator path
2. Add US2 for complete two-example coverage
3. Add US3 to enforce done-gate, protected-branch CI merge blocking, and evidence capture
4. Finish with cross-cutting reconciliation and quickstart evidence

### Parallel Team Strategy

1. One contributor completes foundation contracts/schema/docs
2. Two contributors implement US1 and US2 validators in parallel after foundation
3. One contributor integrates done-gate orchestration and CI enforcement
4. One contributor completes manual evidence flow and polish checklist updates

---

## Notes

- [P] tasks touch different files and avoid dependency conflicts.
- [USx] labels map each story task to a specific user story for traceability.
- Each user story phase is designed to be independently completable and testable.
- Protected-branch enforcement includes both CI status checks and manual screenshot evidence.
