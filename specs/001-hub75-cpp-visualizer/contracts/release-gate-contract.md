# Contract: v1 Pull-Request Merge Gate

## Purpose
Define merge-blocking policy for all pull requests in v1.

## Gate Scope
- Applies to all pull requests targeting protected branches.
- No pull request may bypass required CI quality gate enforcement.

## Required CI Quality Gates
- `example-validation`
- formatting check
- static-analysis check
- simulator build/test
- controller-board build/test

## Enforcement Rules
- Merge MUST be blocked unless every required CI quality gate is present and passing.
- If any required gate is missing, merge MUST remain blocked.
- If any required gate is failing, merge MUST remain blocked.

## Evidence and Audit
- Validation output MUST include the pull request identifier and per-gate state (`missing`, `failing`, `passing`).
- Release readiness records SHOULD include references to successful runs for all required gates.

## Failure Contract
- Any attempt to merge a pull request without passing all required CI quality gates is a policy violation.
- Policy violations MUST trigger corrective action before release approval.
