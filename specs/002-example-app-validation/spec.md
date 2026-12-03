# Feature Specification: Example App Validation

**Feature Branch**: `002-example-app-validation`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "It must be possible to compile and run the 2 example applications in the simulator. This should be tested before the application is considered done."

## Clarifications

### Session 2026-12-03

- Q: How is "expected visual output" evaluated for each example app? → A: Each example app MUST pass explicit content, timing, and loop behavior checks: (1) content checkpoints match documented expected patterns/colors at defined checkpoints, (2) observed checkpoint timing stays within documented tolerance, and (3) loop behavior repeats correctly without freeze, premature stop, or unintended frame sequence changes.
- Q: Which pull request targets must run done-gate CI and require a passing status check before merge? → A: Protected branches only.
- Q: Which exact CI command set should be mandatory for pull requests targeting protected branches? → A: Run only `scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>` and let it invoke all underlying checks.
- Q: What is the required CI status check name that branch protection will enforce for protected-branch pull requests? → A: `example-validation`.
- Q: How should the spec require verification that protected-branch rules actually enforce the `example-validation` required status check? → A: Manual verification only by capturing a repository settings screenshot showing `example-validation` as required.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run Example App 1 in Simulator (Priority: P1)

As a project user, I can build and run the first documented example application in the simulator so
I can verify the baseline simulator workflow works end-to-end.

**Why this priority**: If the first example cannot run, core onboarding and confidence are blocked.

**Independent Test**: Can be fully tested by running the documented build and run flow for Example 1
and confirming the simulator starts and passes documented content, timing, and loop checks.

**Acceptance Scenarios**:

1. **Given** a fresh checkout with prerequisites installed, **When** the user follows the documented
   steps for Example 1, **Then** the example builds successfully.
2. **Given** Example 1 is built, **When** the user launches it in the simulator, **Then** expected
  visual output is accepted only when all documented content, timing, and loop checks pass without
  manual code changes.

---

### User Story 2 - Run Example App 2 in Simulator (Priority: P2)

As a project user, I can build and run the second documented example application in the simulator so
I can validate that multiple sample workflows are usable.

**Why this priority**: A second working example demonstrates broader usability and reduces onboarding
risk for new users.

**Independent Test**: Can be tested by following documented build/run steps for Example 2 and
confirming successful simulator execution.

**Acceptance Scenarios**:

1. **Given** prerequisites are met, **When** the user follows documented steps for Example 2,
  **Then** the example builds successfully and runs in the simulator with all documented content,
  timing, and loop checks passing.

---

### User Story 3 - Enforce Done Criteria with Example Validation (Priority: P3)

As a project maintainer, I can verify completion criteria that require both examples to compile and
run in the simulator before work is considered done.

**Why this priority**: Prevents regressions where examples silently break while core code evolves.

**Independent Test**: Can be tested by executing the documented completion validation checklist and
confirming both examples pass before release or merge approval.

**Acceptance Scenarios**:

1. **Given** a change proposed for completion, **When** done validation is executed, **Then** the
  change is considered done only if both examples compile, run, and pass documented content,
  timing, and loop checks in the simulator.
2. **Given** a pull request targeting a protected branch, **When** branch protection is reviewed,
  **Then** a repository settings screenshot shows required status check `example-validation`.

---

### Edge Cases

- What happens when Example 1 builds but fails during simulator startup?
- What happens when Example 2 requires stale or missing assets?
- How does validation behave when one example passes and the other fails?
- What happens when simulator runtime changes introduce behavior drift in example output?
- What happens when content checkpoints mismatch documented expected patterns/colors?
- What happens when checkpoint timing exceeds documented tolerance?
- What happens when loop behavior freezes, stops early, or diverges from documented sequence?

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: System MUST provide two named example applications intended for simulator validation.
- **FR-002**: System MUST provide documented steps to compile and run Example 1 in the simulator.
- **FR-003**: System MUST provide documented steps to compile and run Example 2 in the simulator.
- **FR-004**: Users MUST be able to execute each example in the simulator without modifying example
  source.
- **FR-005**: System MUST define completion criteria requiring successful compile and simulator run
  results for both examples.
- **FR-006**: System MUST provide clear failure feedback when either example fails to compile or run
  during validation.
- **FR-007**: System MUST ensure done validation is repeatable and uses the same documented commands
  or steps across runs.
- **FR-008**: System MUST define explicit pass/fail rules for expected visual output per example app,
  covering content checkpoints, timing tolerance, and loop behavior.
- **FR-009**: System MUST record which visual output check failed (`content`, `timing`, or `loop`)
  when an example app fails validation.
- **FR-010**: System MUST run done-gate validation automatically for pull requests targeting
  protected branches.
- **FR-011**: System MUST require a passing done-gate CI status check before pull requests
  targeting protected branches can be merged.
- **FR-012**: CI validation for pull requests targeting protected branches MUST execute
  `scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>` as the required
  validation command.
- **FR-013**: Protected-branch merge policy MUST require the `example-validation` status check and
  MUST block merge when that check is failing or missing.
- **FR-014**: System MUST require manual verification evidence of protected-branch required status-
  check enforcement by capturing a repository settings screenshot showing `example-validation` as
  required.

### Key Entities *(include if feature involves data)*

- **Example Application**: A runnable sample project used to validate simulator workflow; includes
  name, source location, and expected output description.
- **Validation Run**: A single attempt to compile and run both examples in simulator mode, including
  per-example pass/fail results and failure notes.
- **Done Criteria Record**: A completion checkpoint showing whether both example validations passed
  for a candidate change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of completion validations require both examples to compile successfully.
- **SC-002**: 100% of completion validations require both examples to launch and display expected
  simulator output.
- **SC-003**: At least 95% of validation runs are reproducible by the same user following documented
  steps without ad-hoc corrections.
- **SC-004**: 100% of failed validation runs provide actionable feedback identifying which example and
  which step failed.
- **SC-005**: 100% of completion validations require both example apps to pass all three visual
  output check categories (`content`, `timing`, and `loop`).
- **SC-006**: 100% of failed visual validations identify the failing category and failed checkpoint.
- **SC-007**: 100% of pull requests targeting protected branches are blocked from merge when the
  done-gate CI validation status check is failing or missing.
- **SC-008**: 100% of protected-branch pull requests expose an `example-validation` status check
  result produced by CI.
- **SC-009**: 100% of protected-branch enforcement checks include a repository settings screenshot
  showing `example-validation` configured as a required status check.

## Assumptions

- The project continues to maintain exactly two simulator-targeted example applications for this
  feature scope.
- Simulator prerequisites are available in the user environment before validation.
- Validation is performed by a single operator workflow unless expanded in future scope.
- Hardware-target deployment behavior remains governed by the broader project spec and is not changed
  by this feature.
