# Quickstart: Validate Two Example Applications in Simulator

## Prerequisites
- Repository checkout at target candidate revision
- Simulator runtime prerequisites installed
- Build toolchain available per project documentation

## 1) Build Example 1

```bash
scripts/validation/validate_example01.sh --phase compile
```

Expected outcome:
- Example 1 compiles successfully.

## 2) Run Example 1 in Simulator

```bash
scripts/validation/validate_example01.sh --phase run
scripts/validation/validate_example01.sh --phase visual-checks
```

Expected outcome:
- Simulator launches and Example 1 passes `content`, `timing`, and `loop` checks.

## 3) Build Example 2

```bash
scripts/validation/validate_example02.sh --phase compile
```

Expected outcome:
- Example 2 compiles successfully.

## 4) Run Example 2 in Simulator

```bash
scripts/validation/validate_example02.sh --phase run
scripts/validation/validate_example02.sh --phase visual-checks
```

Expected outcome:
- Simulator launches and Example 2 passes `content`, `timing`, and `loop` checks.

## 5) Record Done-Gate Validation

```bash
scripts/validation/validate_done_gate.sh --record --candidate "$BRANCH"
```

Expected outcome:
- Validation run result is PASS only if both examples pass compile, run, and all visual checks.

## 6) Failure Handling
- If any step fails, capture:
  - example identifier,
  - failed step (`compile` or `run`),
  - failed visual check category (`content`, `timing`, or `loop`) when applicable,
  - failed checkpoint name when applicable,
  - actionable failure message.
- Candidate remains blocked from done status until both examples pass.

## References
- Validation semantics: `contracts/validation-contract.md`
- Documentation obligations: `contracts/documentation-contract.md`
- Entities and state transitions: `data-model.md`
