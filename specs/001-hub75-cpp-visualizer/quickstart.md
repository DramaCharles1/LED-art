# Quickstart: Validate HUB75 C++ LED Visualizer V1

## Prerequisites
- Linux development environment
- CMake and a C++17-capable compiler
- SDL2 development libraries
- Catch2 available to the build
- Baseline controller and HUB75 panel connected for hardware validation

## 1) Configure and build
From repository root:

```bash
cmake -S . -B build
cmake --build build
```

Expected outcome:
- Build completes successfully for shared core and simulator target.

## 2) Run simulator with required example applications

```bash
./build/bin/ledart run --target simulator --source apps/examples/example1 --entry main.cpp --profile v1-baseline
./build/bin/ledart run --target simulator --source apps/examples/example2 --entry main.cpp --profile v1-baseline
```

Expected outcome:
- Both example applications compile and launch in simulator mode.
- Virtual HUB75 panel updates frames from each example application.

## 3) Validate profile constraints

```bash
./build/bin/ledart validate-profile --profile v1-baseline
```

Expected outcome:
- Validation succeeds for baseline profile.
- Non-matching profile attempts are rejected with corrective message.

## 4) Run unit tests

```bash
ctest --test-dir build --output-on-failure
```

Expected outcome:
- Catch2 unit tests for shared rendering/animation logic pass.

## 5) Run hardware baseline target with a validated example app

```bash
./build/bin/ledart run --target hardware-baseline --source apps/examples/example1 --entry main.cpp --profile v1-baseline
```

Expected outcome:
- Same app logic executes on baseline controller.
- Connected HUB75 panel shows expected visual behavior.

Note: a `ledart` binary built on the host has no link to a controller. The command builds the
application and checks the profile, then reports that no controller is reachable. Run the
application on the controller by building the firmware described in
`docs/hardware/baseline-deployment.md`.

## 6) Record parity sign-off

```bash
./build/bin/ledart parity signoff --scenario scenario-01 --sim-run run-sim-01 --hw-run run-hw-01 --result accepted --notes "single-user verification"
```

Expected outcome:
- Parity result is recorded for the reference scenario (stored in `.ledart/parity-results.tsv`,
  or the file named by `LEDART_PARITY_STORE`).
- Scenario IDs are listed in `docs/hardware/parity-reference-scenarios.md`.

## 7) Validate pull-request merge gate

Confirm repository policy for all pull requests requires passing CI quality gates:

- Required gates: `example-validation`, formatting check, static-analysis check,
  simulator build/test, controller-board build/test
- Merge policy: pull requests are blocked when any required gate is missing or failing

Expected outcome:
- Pull-request merges are blocked until all required gates report success.

## Validation Notes
- Use `contracts/cli-contract.md` for command behavior and error semantics.
- Use `contracts/profile-contract.md` for baseline profile validation expectations.
- Use `contracts/release-gate-contract.md` for pull-request merge-gate rules.
- Use `data-model.md` for run/parity record semantics used during testing.
