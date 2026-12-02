# Contract: Example Workflow Documentation

## Purpose
Define required documentation coverage for two simulator example workflows.

## Required Documentation Sections
1. Project context for example validation intent.
2. Prerequisites for simulator execution.
3. Compile and run steps for `example-01`.
4. Compile and run steps for `example-02`.
5. Done-gate validation procedure covering both examples.
6. Troubleshooting guidance for compile/run failures.

## Documentation Quality Rules
- Steps MUST be executable in order without source modification.
- Steps MUST identify expected outcomes for success verification.
- Failure guidance MUST map to actionable next steps.

## Release Gate Rule
- A release candidate is incomplete if any required documentation section is missing or outdated
  relative to current validation commands.
