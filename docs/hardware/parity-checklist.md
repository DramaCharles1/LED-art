# Parity Review Checklist

Use this checklist once per reference scenario in
[parity-reference-scenarios.md](parity-reference-scenarios.md). The single operator may complete it
as a self-review.

## Before the comparison

- [ ] `ledart validate-profile --profile v1-baseline` succeeds.
- [ ] The panel and controller match the baseline references in
      [baseline-deployment.md](baseline-deployment.md).
- [ ] The simulator and hardware runs use the same, unmodified application entry file.
- [ ] The simulator run ID and hardware run ID are written down.

## Compare the output

- [ ] Geometry: the image fills the 64x32 panel with the same layout, orientation, and no mirrored or
      shifted columns or rows.
- [ ] Color: hues match; no swapped color channels.
- [ ] Motion: the animation advances in the same direction and sequence, with no visible freezes or
      skipped steps.
- [ ] The behavior described for the scenario in the catalog is visible on the hardware.
- [ ] Any brightness or flicker difference is explained by the documented simulator simplification
      (no scan multiplexing, PWM, or refresh-timing emulation).

## Record the decision

- [ ] Every item above holds: record `accepted`.
- [ ] An item fails: record `rejected` and put the failed item in `--notes`.

```bash
ledart parity signoff --scenario <scenario-id> --sim-run <sim-run-id> --hw-run <hw-run-id> \
    --result <accepted|rejected> --notes "<reason>"
```

The scenario is reviewed only when a sign-off is recorded. Every reference scenario needs one.
