# Example Workflows

A walkthrough for a first-time user, using the two required example applications. Work from the
repository root. See the [user manual](v1-user-manual.md) for the full command reference.

## 1. Build

```bash
cmake -S . -B build
cmake --build build
```

## 2. Run example 1: scrolling rainbow

```bash
./build/bin/ledart run --target simulator --source apps/examples/example1 --entry main.cpp \
    --profile v1-baseline
```

A window shows the virtual panel. A diagonal rainbow scrolls one step per frame, and the colors wrap
without a visible seam. Close the window, press Escape, or press Ctrl-C to stop. The status lines
look like:

```text
Run <id>: building 'main.cpp' for simulator...
Run <id>: stopped after <n> frames on simulator.
```

Add `--frames 60` to end the run on its own (`completed after 60 frames`).

## 3. Run example 2: bouncing ball

```bash
./build/bin/ledart run --target simulator --source apps/examples/example2 --entry main.cpp \
    --profile v1-baseline
```

An orange ball bounces off every edge and leaves a fading trail. It keeps its state on the canvas
between frames: each frame dims the previous image, then draws the ball at its new position.

## 4. Check both examples at once

```bash
scripts/validation/validate_examples_simulator.sh
```

The script compiles and runs both examples without needing a display, and exits non-zero if either
fails. This is the `example-validation` gate every pull request must pass.

## 5. Make your own copy and break it on purpose

Copy an example, run the copy, then introduce an error to see the feedback:

```bash
cp -r apps/examples/example1 apps/demo/my-app
```

Delete a semicolon in `apps/demo/my-app/main.cpp` and run it:

```bash
./build/bin/ledart run --target simulator --source apps/demo/my-app --entry main.cpp \
    --profile v1-baseline --frames 30
```

The run ends `failed` with an `error[build] target=simulator` line quoting the compiler's message
and a `hint:` line saying what to check. No window opens, and the exit code is non-zero. Restore the
semicolon and run the same command again: it now builds and ends `completed after 30 frames`.

Other things to try: misspell a name (the hint points at spelling and missing includes), remove
`ledart_app_frame` (the `run` phase explains the required function), or pass
`--profile v2` (rejected before any build, because only `v1-baseline` exists in v1).

## 6. Run on the baseline hardware

1. Confirm the profile: `./build/bin/ledart validate-profile --profile v1-baseline`.
2. Build and flash the controller firmware with your entry file, as described in
   [baseline-deployment.md](../hardware/baseline-deployment.md).
3. Check the panel shows what the simulator showed.

Running `ledart run --target hardware-baseline ...` on the host compiles your file and checks the
profile, then reports that no controller is reachable; it does not drive the panel.

## 7. Record parity

Review each example against [parity-reference-scenarios.md](../hardware/parity-reference-scenarios.md)
(`scenario-01` is example 1 and `scenario-02` is example 2) using the
[parity checklist](../hardware/parity-checklist.md), then record the result:

```bash
./build/bin/ledart parity signoff --scenario scenario-01 --sim-run <sim-run-id> \
    --hw-run <hw-run-id> --result accepted --notes "single-user verification"
```

The simulator run ID is printed on the first line of each `ledart run`.
