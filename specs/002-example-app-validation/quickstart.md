# Quickstart: Validate Two Example Applications in Simulator

## Prerequisites
- Repository checkout at target candidate revision
- Simulator runtime prerequisites installed
- Build toolchain available per project documentation

## 1) Build Example 1

```bash
# Replace with project-documented command
<build-command-for-example-01>
```

Expected outcome:
- Example 1 compiles successfully.

## 2) Run Example 1 in Simulator

```bash
# Replace with project-documented command
<run-command-for-example-01>
```

Expected outcome:
- Simulator launches and Example 1 displays expected output.

## 3) Build Example 2

```bash
# Replace with project-documented command
<build-command-for-example-02>
```

Expected outcome:
- Example 2 compiles successfully.

## 4) Run Example 2 in Simulator

```bash
# Replace with project-documented command
<run-command-for-example-02>
```

Expected outcome:
- Simulator launches and Example 2 displays expected output.

## 5) Record Done-Gate Validation

```bash
# Replace with project-documented command
<record-validation-result-command>
```

Expected outcome:
- Validation run result clearly indicates PASS only if both examples compiled and ran.

## 6) Failure Handling
- If any step fails, capture:
  - example identifier,
  - failed step (`compile` or `run`),
  - actionable failure message.
- Candidate remains blocked from done status until both examples pass.

## References
- Validation semantics: `contracts/validation-contract.md`
- Documentation obligations: `contracts/documentation-contract.md`
- Entities and state transitions: `data-model.md`
