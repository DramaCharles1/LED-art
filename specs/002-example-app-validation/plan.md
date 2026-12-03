# Implementation Plan: Example App Validation

**Branch**: `002-example-app-validation` | **Date**: 2026-12-03 | **Spec**: `specs/002-example-app-validation/spec.md`

**Input**: Feature specification from `specs/002-example-app-validation/spec.md`

**Note**: This template is filled in by the `/speckit-plan` command; its definition describes the execution workflow.

## Summary

Define and validate a done-gate workflow requiring two example applications to compile and run in
the simulator before completion is accepted. Include explicit pass/fail checks for visual output
content, timing tolerance, and loop behavior for each example, plus actionable failure reporting.
Enforce this workflow in CI for pull requests targeting protected branches using required status
check `example-validation`.

## Technical Context

<!--
  ACTION REQUIRED: Replace the content in this section with the technical details
  for the project. The structure here is presented in advisory capacity to guide
  the iteration process.
-->

**Language/Version**: C++17 (example applications and simulator runtime context)

**Primary Dependencies**: CMake build tooling, SDL2 simulator runtime, baseline test harness tooling
for validation execution and reporting, repository CI with protected-branch status checks

**Storage**: File-based artifacts only (example source, docs, run logs, validation records)

**Testing**: Repeatable simulator compile/run validation for two examples; explicit visual-output
category checks (`content`, `timing`, `loop`); done-gate pass/fail checks; CI execution via
`scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>`; manual branch-protection
verification evidence via repository settings screenshot showing required status check
`example-validation`

**Target Platform**: Linux desktop simulator environment used by project contributors

**Project Type**: Documentation and validation workflow feature for simulator-targeted example apps

**Performance Goals**: 100% done-gate enforcement for two examples; >=95% reproducible validation
runs following documented steps

**Constraints**: Exactly two maintained examples; no manual source edits required during validation;
actionable failure reporting is required; each example must pass content, timing, and loop checks;
pull requests targeting protected branches must be blocked from merge when required status check
`example-validation` is failing or missing; enforcement verification uses manual screenshot evidence
captured from repository branch-protection settings

**Scale/Scope**: Single-operator workflow for v1 done validation across two simulator examples

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Pre-Phase-0 Gate Review (PASS):
- Principle I (HUB75 Fidelity and Hardware Parity): This feature does not alter parity behavior;
  it strengthens simulator example validation confidence ahead of broader parity checks.
- Principle II (C++-Driven Creative Iteration): Ensures C++ example applications remain runnable in
  simulator workflow.
- Principle III (Testing Is Non-Negotiable): Introduces explicit done-gate checks for two examples,
  including visual check categories that are objectively pass/fail, and enforces merge gating via
  required CI status check `example-validation` on protected branches with verification evidence.
- Principle IV (Documentation as Product Surface): Requires documented compile/run steps and failure
  handling guidance.
- Principle V (Maintainable Engineering Quality): Uses repeatable validation criteria and consistent
  pass/fail signals.

Post-Phase-1 Design Re-Check (PASS):
- Artifacts define repeatable validation process, entities, and contracts for done-gate enforcement.
- Artifacts define protected-branch CI enforcement, required status-check policy, and manual
  verification evidence requirements.
- No constitution violations identified; no waivers required.

## Project Structure

### Documentation (this feature)

```text
specs/002-example-app-validation/
├── plan.md              # This file (/speckit-plan command output)
├── research.md          # Phase 0 output (/speckit-plan command)
├── data-model.md        # Phase 1 output (/speckit-plan command)
├── quickstart.md        # Phase 1 output (/speckit-plan command)
├── contracts/           # Phase 1 output (/speckit-plan command)
└── tasks.md             # Phase 2 output (/speckit-tasks command - NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
examples/
├── example-01/
└── example-02/

simulator/

docs/
├── manual/
└── validation/

tests/
└── integration/

scripts/
└── validation/
```

**Structure Decision**: Keep existing project shape and add/maintain explicit example and validation
surfaces so done-gate checks are predictable and easy to execute.

## Complexity Tracking

No constitution violations requiring justification.
