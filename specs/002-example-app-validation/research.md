# Phase 0 Research: Example App Validation

## Decision 1: Enforce done-gate by validating two examples in simulator
- Decision: A change is considered done only when both example applications compile and run in the
  simulator using documented steps.
- Rationale: Directly satisfies spec acceptance and reduces regressions in onboarding paths.
- Alternatives considered:
  - Validate only one example: rejected because it weakens coverage and misses multi-example drift.
  - Optional validation only: rejected because done criteria must be enforceable.

## Decision 2: Keep validation steps command-stable and repeatable
- Decision: Define one canonical validation workflow with stable commands/steps reused across runs.
- Rationale: Repeatability is required by FR-007 and supports reliable release checks.
- Alternatives considered:
  - Allow ad-hoc local commands: rejected due to inconsistent outcomes.
  - Per-user custom scripts: rejected due to maintainability overhead.

## Decision 3: Require actionable per-example failure reporting
- Decision: Validation output must identify the failing example and failed step.
- Rationale: Fast diagnosis supports user success and avoids ambiguous failures.
- Alternatives considered:
  - Generic pass/fail only: rejected due to poor troubleshooting value.
  - Detailed low-level logs only: rejected for usability; concise actionable summaries are required.

## Decision 4: Keep scope simulator-focused for this feature
- Decision: This feature validates simulator example workflows and does not expand hardware parity
  scope.
- Rationale: Aligns with feature intent while preserving existing hardware governance in other specs.
- Alternatives considered:
  - Include hardware execution checks in done gate: rejected as out-of-scope for this feature.

## Decision 5: Keep exactly two maintained examples in v1 scope
- Decision: Define two named examples as required validation targets.
- Rationale: Matches the spec and balances confidence with manageable maintenance effort.
- Alternatives considered:
  - Expand to N examples now: rejected due to scope creep.
  - Reduce to one example: rejected due to insufficient coverage.

## Clarification Resolution Summary
No unresolved technical-context clarifications remain for this feature plan.
