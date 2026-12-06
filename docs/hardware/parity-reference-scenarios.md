# Parity Reference Scenarios

A reference scenario is a fixed application whose output on the simulator and on the baseline
hardware a reviewer compares. v1 defines the scenarios below. **Each scenario MUST receive an
explicit sign-off (`accepted` or `rejected`)** before hardware parity is considered reviewed; v1
allows the single operator to sign off their own comparison, and no media artifacts are required.

The scenario list is defined in `core/src/reference_scenarios.cpp`, and a unit test checks that this
page lists every scenario.

## Scenario catalog

| Scenario ID | Title | Application | What the reviewer compares |
|-------------|-------|-------------|----------------------------|
| `scenario-01` | Scrolling rainbow | [apps/examples/example1](../../apps/examples/example1/) | The gradient moves continuously, colors wrap without a visible seam, and every frame differs from the previous one. |
| `scenario-02` | Bouncing ball with fading trail | [apps/examples/example2](../../apps/examples/example2/) | The ball reverses at every edge and never leaves the panel, and the trail fades smoothly behind it. |
| | `scenario-03` | Generated static image | [apps/examples/generated-image](../../apps/examples/generated-image/) | The letterboxed test image (generated from `tests/fixtures/images/sample.png` by `ledart generate`) appears on the full 64x32 panel exactly as in the simulator preview: same fitted placement, black letterbox, and color mapping; the display is static (no motion). Brightness differences are the documented PWM-depth divergence, not a mismatch. |


## Sign-off requirements

For each scenario:

1. Run the application in the simulator and note the run ID that `ledart run` prints
   (`Run <id>: ...`).
2. Run the same application, unchanged, on the baseline hardware (see
   [baseline-deployment.md](baseline-deployment.md)) and choose a label for that run, for example
   `run-hw-01`; firmware runs have no printed ID.
3. Review the output with [parity-checklist.md](parity-checklist.md).
4. Record the outcome:

   ```bash
   ledart parity signoff --scenario scenario-01 --sim-run <sim-run-id> --hw-run <hw-run-id> \
       --result accepted --notes "single-user verification"
   ```

   Use `--result rejected` when the hardware output does not match; add a note saying why.

Sign-offs are appended to `.ledart/parity-results.tsv` (override the location with the
`LEDART_PARITY_STORE` environment variable). A later sign-off for the same scenario supersedes an
earlier one in review, and the command lists the scenarios that still have no sign-off.

## Known simulator differences

The simulator shows whole frames with full 8-bit color. It does not emulate HUB75 scan multiplexing,
PWM bit-planes, or refresh timing, so brightness and flicker on a physical panel can differ. These
differences alone are not a reason to reject a scenario; a mismatch in motion, geometry, or color is.
