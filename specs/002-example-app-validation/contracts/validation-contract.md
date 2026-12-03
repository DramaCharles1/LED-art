# Contract: Example Validation Done Gate

## Purpose
Define the external validation contract that determines if a candidate change is done based on two
example applications compiling and running in the simulator.

## Validation Scope
- Targets exactly two required examples:
  - `example-01`
  - `example-02`

## Inputs
- Candidate reference (branch/build identifier)
- Example source locations
- Simulator execution environment prepared per documentation

## Required Checks Per Example
1. Compile check: build succeeds.
2. Run check: simulator starts and example shows expected behavior summary.
3. Content check: documented checkpoints match expected visual patterns/colors.
4. Timing check: checkpoint timing remains within documented tolerance.
5. Loop check: loop repeats correctly with no freeze, premature stop, or unintended sequence drift.

## Pass/Fail Contract
- Overall validation result is `PASS` only if both examples pass compile, run, content, timing, and
  loop checks.
- Overall validation result is `FAIL` if any example fails any required check.

## Failure Reporting Contract
For each failed example, output MUST include:
- example identifier,
- failed step (`compile` or `run`),
- failed visual category (`content`, `timing`, or `loop`) when applicable,
- failed checkpoint name when applicable,
- actionable failure message.

## Done Eligibility Contract
- Candidate can be marked done only when validation result is `PASS`.
- Failed validation MUST block done status.

## Repeatability Contract
- Validation MUST use the same documented commands/steps across runs unless documentation is
  explicitly updated.
