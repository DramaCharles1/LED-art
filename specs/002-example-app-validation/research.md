# Phase 0 Research: Example App Validation

## Decision 1: Enforce done-gate by validating two examples in simulator
- Decision: A change is considered done only when both example applications compile and run in the
  simulator using documented steps.
- Rationale: Directly satisfies spec acceptance and reduces regressions in onboarding paths.
- Alternatives considered:
  - Validate only one example: rejected because it weakens coverage and misses multi-example drift.
  - Optional validation only: rejected because done criteria must be enforceable.

## Decision 2: Define expected visual output with three explicit categories
- Decision: Validate expected visual output using category-level pass/fail checks for `content`,
  `timing`, and `loop` behavior for each example.
- Rationale: Removes ambiguity from acceptance and creates objective repeatable checks.
- Alternatives considered:
  - Single subjective visual check: rejected due to inconsistent operator interpretation.
  - Content-only checks: rejected because timing and loop regressions would be missed.

## Decision 3: Keep validation steps command-stable and repeatable
- Decision: Define one canonical validation workflow with stable commands/steps reused across runs.
- Rationale: Repeatability is required by FR-007 and supports reliable release checks.
- Alternatives considered:
  - Allow ad-hoc local commands: rejected due to inconsistent outcomes.
  - Per-user custom scripts: rejected due to maintainability overhead.

## Decision 4: Require actionable category-level failure reporting
- Decision: Validation output must identify the failing example, failed step, and failing visual
  category (`content`, `timing`, or `loop`) when relevant.
- Rationale: Fast diagnosis supports user success and avoids ambiguous failures.
- Alternatives considered:
  - Generic pass/fail only: rejected due to poor troubleshooting value.
  - Detailed low-level logs only: rejected for usability; concise actionable summaries are required.

## Decision 5: Keep scope simulator-focused for this feature
- Decision: This feature validates simulator example workflows and does not expand hardware parity
  scope.
- Rationale: Aligns with feature intent while preserving existing hardware governance in other specs.
- Alternatives considered:
  - Include hardware execution checks in done gate: rejected as out-of-scope for this feature.

## Decision 6: Use lightweight CI enforcement command
- Decision: For pull requests targeting protected branches, CI runs only
  `scripts/validation/validate_done_gate.sh --record --candidate <PR_SHA>`, and the script
  orchestrates all underlying compile/run/visual checks.
- Rationale: Keeps CI workflow configuration minimal while preserving full done-gate coverage.
- Alternatives considered:
  - Execute every per-phase example command explicitly in CI: rejected as heavier and redundant with
    gate orchestrator behavior.
  - Split checks between PR and release pipelines: rejected because protected-branch merges require
    full enforcement.

## Decision 7: Standardize required merge-gate status check
- Decision: Protected-branch policy requires status check name `example-validation`; merge is
  blocked when the check is failing or missing.
- Rationale: Stable status-check naming is required for deterministic branch protection.
- Alternatives considered:
  - Environment-specific check names: rejected due to branch-protection drift risk.
  - Optional/non-blocking checks: rejected due to constitution testing gate requirements.

## Decision 8: Use lightweight manual enforcement verification evidence
- Decision: Verify protected-branch required-status-check enforcement by capturing a repository
  settings screenshot showing `example-validation` configured as required.
- Rationale: Lowest operational overhead while still providing explicit evidence for governance
  review.
- Alternatives considered:
  - Automated policy API checks in CI: rejected as heavier than needed for current scope.
  - Failing-merge behavior probe only: rejected due to weaker auditable policy evidence.

## Clarification Resolution Summary
No unresolved technical-context clarifications remain for this feature plan.
