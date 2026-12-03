# Pull-request merge-gate policy

This is the operational policy for the v1 pull-request merge gate. The normative rules are in
[release-gate-contract.md](../../specs/001-hub75-cpp-visualizer/contracts/release-gate-contract.md);
this page records how the repository enforces them.

## Scope

- Applies to every pull request that targets a protected branch.
- No pull request may bypass the required gates.

## Required gates

| Gate | CI job (in `.github/workflows/ci.yml`) | What passing means |
|------|----------------------------------------|--------------------|
| `example-validation` | `example-validation` (reusable workflow `example-validation.yml`) | `scripts/validation/check_release_done_gate.sh`: the v1 manual is present and both required examples compile and run in the simulator |
| formatting check | `formatting-check` | `scripts/dev/format.sh --check` reports no differences |
| static-analysis check | `static-analysis-check` | `cppcheck` reports no findings in `core`, `platform`, `src`, and `apps` |
| simulator build/test | `simulator-build-test` | Full build with the simulator, and `ctest`, pass |
| controller-board build/test | `controller-board-build-test` | Build without the simulator (shared core and hardware runtime), and `ctest`, pass |

## Enforcement

1. Each gate is one job. The `pr-gate` job needs all five jobs and runs even when some fail or are
   skipped (`if: always()`).
2. `pr-gate` maps each job result to a gate state: `success` is `passing`, `skipped` or no result
   is `missing`, anything else is `failing`.
3. `pr-gate` calls `scripts/validation/check_release_pr_gate.sh --pr <id> <gate>=<state> ...`. The
   script prints the pull request identifier, each gate's state, and the verdict, and exits
   non-zero unless all five gates are `passing`. The same rules are implemented and tested in
   `core/src/release_pr_gate_evaluator.cpp`.
4. The `pr-gate` check is the only check branch protection needs to require, because it fails
   whenever any required gate is missing or failing.
5. The report is published in the job summary and uploaded as the `pr-gate-report` artifact. See
   [pull-request-gate-evidence.md](pull-request-gate-evidence.md).

A gate that is missing (job skipped, removed, or never started) blocks the merge exactly like a
failing gate.

## Repository protection settings

Branch protection is configured on the repository host, not in this repository, so it must be set
up once for each protected branch (for example `main`):

- Require a pull request before merging.
- Require status checks to pass before merging, and select the `ci / pr-gate` check.
- Require branches to be up to date before merging.
- Do not allow bypassing the above settings, including for administrators.

Adding or removing a required gate means changing all of: the job list and `needs` of `pr-gate`
in `ci.yml`, the gate list in `check_release_pr_gate.sh`, the required gates in
`release_pr_gate_evaluator`, the contract, and this page.

## Policy violations

Merging a pull request without all required gates passing is a policy violation. Corrective action
(revert or re-validate the merged change, and fix the protection settings that allowed it) is
required before release approval.

## Verifying the policy locally

```bash
# All gates passing: exit status 0, "Merge: eligible"
scripts/validation/check_release_pr_gate.sh --pr 42 \
    example-validation=passing formatting-check=passing static-analysis-check=passing \
    simulator-build-test=passing controller-board-build-test=passing

# A gate missing: exit status 1, "Merge: blocked"
scripts/validation/check_release_pr_gate.sh --pr 42 \
    example-validation=passing formatting-check=passing static-analysis-check=passing \
    simulator-build-test=passing

# v1 done-gate (manual present, both examples compile and run in the simulator)
scripts/validation/check_release_done_gate.sh build
```
