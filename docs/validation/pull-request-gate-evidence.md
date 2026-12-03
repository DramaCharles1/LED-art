# Pull-request gate evidence

Evidence that a pull request met the v1 merge-gate policy
([merge-gate-policy.md](merge-gate-policy.md),
[release-gate-contract.md](../../specs/001-hub75-cpp-visualizer/contracts/release-gate-contract.md)).
Each record names the pull request and the state of every required gate (`missing`, `failing`, or
`passing`). Release-readiness records should also link to the successful run of each gate.

## Where the evidence comes from

- The `pr-gate` job in `.github/workflows/ci.yml` prints the report below in its log and job
  summary and uploads it as the `pr-gate-report` artifact.
- To reproduce a report by hand, run `scripts/validation/check_release_pr_gate.sh --pr <id>
  <gate>=<state> ...` with the states shown by the CI run.

## Template

Copy this block for each pull request that needs a record.

```markdown
### Pull request <id>

- Branch / target: <source branch> into <protected branch>
- Head commit: <sha>
- Recorded by / date: <name>, <YYYY-MM-DD>

| Gate | State | Run |
|------|-------|-----|
| `example-validation` | passing / failing / missing | <link to run> |
| `formatting-check` | passing / failing / missing | <link to run> |
| `static-analysis-check` | passing / failing / missing | <link to run> |
| `simulator-build-test` | passing / failing / missing | <link to run> |
| `controller-board-build-test` | passing / failing / missing | <link to run> |

`pr-gate` report:

    <paste the output of check_release_pr_gate.sh>

- Overall: passing / failing / missing
- Merge: eligible / blocked
- Corrective action (required if any gate is not passing): <what was done, or "none">
```

Rules:

- Overall is `passing` only when all five gates are `passing`; otherwise merge is blocked.
- A gate that did not run is `missing`, not `passing`.
- Merging with a gate that is not `passing` is a policy violation; record the corrective action
  before release approval.

## Sample record

This is a sample showing the format. It does not describe a real pull request: the identifier, commit,
and run references are placeholders.

### Pull request 42 (sample)

- Branch / target: `feature/example` into `main`
- Head commit: `0000000` (placeholder)
- Recorded by / date: sample, 2026-12-03

| Gate | State | Run |
|------|-------|-----|
| `example-validation` | passing | `<run link>` |
| `formatting-check` | passing | `<run link>` |
| `static-analysis-check` | passing | `<run link>` |
| `simulator-build-test` | passing | `<run link>` |
| `controller-board-build-test` | passing | `<run link>` |

`pr-gate` report (output of `check_release_pr_gate.sh`):

    Pull request 42
      example-validation: passing
      formatting-check: passing
      static-analysis-check: passing
      simulator-build-test: passing
      controller-board-build-test: passing
    Overall: passing
    Merge: eligible

- Overall: passing
- Merge: eligible
- Corrective action: none

### Pull request 43 (sample, blocked)

| Gate | State |
|------|-------|
| `example-validation` | passing |
| `formatting-check` | failing |
| `static-analysis-check` | passing |
| `simulator-build-test` | passing |
| `controller-board-build-test` | missing |

    Pull request 43
      example-validation: passing
      formatting-check: failing
      static-analysis-check: passing
      simulator-build-test: passing
      controller-board-build-test: missing
    Overall: failing
    Merge: blocked

- Overall: failing
- Merge: blocked
- Corrective action: fix formatting with `scripts/dev/format.sh`, re-run the `ci` workflow so every
  gate reports, and merge only after `pr-gate` passes.
