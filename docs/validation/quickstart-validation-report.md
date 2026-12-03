# Quickstart validation report

Validation of [quickstart.md](../../specs/001-hub75-cpp-visualizer/quickstart.md) for v1, run on
the development host.

| Item | Value |
|------|-------|
| Date | 2026-12-03 |
| OS | Linux (Ubuntu 24.04) |
| Compiler | g++ 13.3.0 |
| CMake | 3.28.3 |
| Display | none; `SDL_VIDEODRIVER=dummy` |
| Parity store | `LEDART_PARITY_STORE=/tmp/ledart-quickstart-parity.tsv` (scratch file, not the repo store) |

## Summary

| Step | Result |
|------|--------|
| 1. Configure and build | Pass |
| 2. Run both examples in the simulator | Pass |
| 3. Validate profile constraints | Pass |
| 4. Unit tests | Pass (122 of 122) |
| 5. Hardware baseline target | Partial: host-side checks pass; run on a physical controller not performed |
| 6. Record parity sign-off | Pass |
| 7. Pull-request merge gate | Pass |

## 1) Configure and build

```bash
cmake -S . -B build
cmake --build build
```

Result: configure and build completed; `ledart`, `ledart_unit_tests`, and `ledart_parity_tests`
built. Expected outcome met.

## 2) Run simulator with required example applications

```bash
./build/bin/ledart run --target simulator --source apps/examples/example1 --entry main.cpp --profile v1-baseline --frames 30
./build/bin/ledart run --target simulator --source apps/examples/example2 --entry main.cpp --profile v1-baseline --frames 30
```

Output (each, exit status 0):

```text
Run <id>: building 'main.cpp' for simulator...
Run <id>: completed after 30 frames on simulator.
```

`--frames 30` stops the run so it can be scripted. Expected outcome met: both examples compile
and run for 30 frames. The same check runs as the `example-validation` gate through
`scripts/validation/check_release_done_gate.sh`, which also passed.

## 3) Validate profile constraints

```bash
./build/bin/ledart validate-profile --profile v1-baseline
./build/bin/ledart validate-profile --profile other
```

Output:

```text
Profile 'v1-baseline' matches the v1 baseline.
  panel: 64x32, chain 1, scan 1/16
  controller reference: 1005012196737264
  panel reference: 1005004933061424
```

The second command exits with status 1 and prints
`error[validation]: profile MUST be 'v1-baseline' in v1. Field 'profile' is 'other'. Use --profile v1-baseline.`
Expected outcome met: the baseline passes and a non-matching profile is rejected with a corrective
message.

## 4) Run unit tests

```bash
ctest --test-dir build --output-on-failure
```

Result: `100% tests passed, 0 tests failed out of 122`. Expected outcome met.

## 5) Run hardware baseline target

```bash
./build/bin/ledart run --target hardware-baseline --source apps/examples/example1 --entry main.cpp --profile v1-baseline
```

Output (exit status 1):

```text
Run <id>: building 'main.cpp' for hardware-baseline...
error[run] target=hardware-baseline: No baseline controller is reachable from this ledart binary. Build and flash the controller firmware as described in docs/hardware/baseline-deployment.md.
Run <id>: failed.
```

This is the documented host behavior: a `ledart` binary built on the host has no link to a
controller, so it builds the application, checks the profile, and reports that no controller is
reachable. The shared code the firmware uses (core and the hardware runtime) is built and tested
by the host build and by the controller-board build/test gate.

Not verified: running the firmware on a physical ESP32 controller and HUB75 panel. No hardware was
available for this run, so the expected outcome "same app logic executes on the baseline controller
and the panel shows the expected visual behavior" is open. It is covered by the manual parity
sign-off for each reference scenario (step 6 and `docs/hardware/parity-checklist.md`), which a
reviewer must complete on real hardware before v1 acceptance.

## 6) Record parity sign-off

```bash
./build/bin/ledart parity signoff --scenario scenario-01 --sim-run run-sim-01 --hw-run run-hw-01 --result accepted --notes "single-user verification"
```

Output (exit status 0):

```text
Recorded parity-001: scenario-01 accepted (simulator run run-sim-01, hardware run run-hw-01, signed by <user>) in /tmp/ledart-quickstart-parity.tsv.
Scenarios still without a sign-off: scenario-02.
```

The record was written as a tab-separated line to the scratch store. This run used placeholder run
identifiers to exercise the command; it is not a real parity sign-off, and the scratch file is not
part of the repository.

## 7) Validate pull-request merge gate

```bash
scripts/validation/check_release_pr_gate.sh --pr 42 example-validation=passing formatting-check=passing \
    static-analysis-check=passing simulator-build-test=passing controller-board-build-test=passing
scripts/validation/check_release_pr_gate.sh --pr 42 example-validation=passing formatting-check=failing \
    static-analysis-check=passing simulator-build-test=passing
```

Results: the first reports `Overall: passing` and `Merge: eligible` (exit 0). The second reports
`formatting-check: failing`, `controller-board-build-test: missing`, `Overall: failing`, and
`Merge: blocked` (exit 1). Expected outcome met: a missing or failing gate blocks the merge.

The policy and its CI wiring are in [merge-gate-policy.md](merge-gate-policy.md). Branch
protection itself is configured on the repository host and is not checked by this report.

## Open items

- Run the firmware on the baseline controller and HUB75 panel, and record real parity sign-offs for
  `scenario-01` and `scenario-02` (quickstart step 5 and 6 on hardware).
- Confirm on the repository host that branch protection requires the `ci / pr-gate` check.
