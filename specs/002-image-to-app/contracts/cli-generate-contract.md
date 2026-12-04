# Contract: v1 Generate CLI Workflow

## Purpose

Define the external command contract for converting a static image into a LED display application
project via the existing `ledart` CLI.

## Command Surface

### Generate application from image

- Command:
  `ledart generate --image <path> --out <dir> [--profile v1-baseline]`
- Behavior:
  - Validates the input image, decodes it, composites alpha onto black, scales it to fit the
    64x32 baseline panel preserving aspect ratio (letterbox), quantizes colors with nearest-color
    mapping, and writes a complete application project to `<dir>`.
  - Writes exactly `main.cpp`, `image_data.hpp`, and `README.md` (see
    `generated-app-contract.md`).
  - Output is deterministic: identical input bytes and options produce byte-identical project
    files.
  - Reuses the feature 001 baseline board profile validator for `--profile`.

## Input Validation Rules

- `--image` MUST point to a readable file whose detected format is PNG, JPEG, or BMP (detection is
  by magic bytes, not extension).
- Animated or multi-frame inputs (GIF, APNG) MUST be rejected.
- Image dimensions MUST each be <= 4096 pixels.
- `--out` MUST be a writable directory path (created if missing).
- `--profile`, when given, MUST be `v1-baseline` in v1.

## Output Contract

- On success:
  - human-readable status summary to stdout including detected format, original dimensions, fitted
    placement (`fit_width x fit_height` at `offset_x,offset_y`), and files written,
  - exit code `0`.
- On failure:
  - structured diagnostic to stderr,
  - no project files written to `<out>`,
  - non-zero exit code.

## Error Contract

- Unreadable or missing file: message includes the path and the I/O reason.
- Unsupported format: message lists the supported formats (PNG, JPEG, BMP).
- Animated input: message states v1 supports static images only.
- Dimension limit exceeded: message includes the offending dimensions and the 4096x4096 limit.
- Unwritable output directory: message includes the path and the filesystem reason.
- Profile mismatch: message reuses the feature 001 profile mismatch diagnostics.

## Compatibility Rule

- This command is an additive extension of the feature 001 CLI; existing commands and their
  contracts remain unchanged.
