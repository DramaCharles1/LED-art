# Contract: v1 Baseline Board Profile

## Purpose
Define the v1 baseline panel/controller profile contract used by simulator and hardware runs.

## Profile Identifier
- `v1-baseline`

## Baseline References
- Controller reference: `1005012196737264`
- HUB75 panel reference: `1005004933061424`

## Required Profile Fields
- `controller_model_ref` (string)
- `panel_model_ref` (string)
- `width_px` (integer)
- `height_px` (integer)
- `chain_length` (integer)
- `scan_mode` (string)

## Baseline Profile Values
- `width_px`: `64`
- `height_px`: `32`
- `chain_length`: `1`
- `scan_mode`: `1/16`
- These dimension values are the implemented defaults (`core/src/board_profile.cpp`) and MUST be
  confirmed against the referenced panel before hardware sign-off.

## Validation Rules
- `controller_model_ref` MUST equal the baseline controller reference.
- `panel_model_ref` MUST equal the baseline panel reference.
- `width_px`, `height_px`, `chain_length`, and `scan_mode` MUST match baseline profile values.
- Any mismatch MUST be rejected before run execution.

## Compatibility Rule
- In v1, only one profile is supported.
- Future profiles MUST use new profile identifiers and explicit compatibility notes.

## Parity Sign-off Rule
- Each reference scenario MUST have explicit parity sign-off (`accepted` or `rejected`).
- Single-user self-sign-off is allowed in v1.
