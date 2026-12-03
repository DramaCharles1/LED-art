# Contract: Example Workflow Documentation

## Purpose
Define required documentation coverage for two simulator example workflows.

## Required Documentation Sections
1. Project context for example validation intent.
2. Prerequisites for simulator execution.
3. Compile and run steps for `example-01`.
4. Compile and run steps for `example-02`.
5. Visual output rubric defining `content`, `timing`, and `loop` checks with named checkpoints.
6. Done-gate validation procedure covering both examples.
7. Protected-branch enforcement verification procedure with repository settings screenshot evidence
  for required status check `example-validation`.
8. Troubleshooting guidance for compile/run and visual-check failures.

## Documentation Quality Rules
- Steps MUST be executable in order without source modification.
- Steps MUST identify expected outcomes for success verification.
- Visual verification steps MUST identify checkpoint names and timing tolerance values.
- Protected-branch verification steps MUST identify where enforcement screenshot evidence is stored.
- Failure guidance MUST map to actionable next steps.

## Release Gate Rule
- A release candidate is incomplete if any required documentation section is missing or outdated
  relative to current validation commands.
