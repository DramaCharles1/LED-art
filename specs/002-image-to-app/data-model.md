# Data Model: Image-to-App Generator V1

## Entity: Source Image

- Description: The user-provided raster image plus metadata used as generation input.
- Fields:
  - `source_path` (string): Filesystem path to the input image.
  - `format` (enum): `png`, `jpeg`, or `bmp`, detected from magic bytes (not file extension).
  - `width_px` (integer): Original image width.
  - `height_px` (integer): Original image height.
  - `has_alpha` (boolean): Whether the decoded image carries an alpha channel.
  - `animated` (boolean): Whether the input is animated/multi-frame.
- Validation rules:
  - The file MUST exist and be readable.
  - `format` MUST be one of the three supported formats.
  - `animated` MUST be false in v1; animated inputs are rejected (FR-011).
  - `width_px` and `height_px` MUST each be <= 4096 (research Decision 5).

## Entity: Generation Request

- Description: One invocation of the `ledart generate` subcommand, including input, target profile,
  and options; holds status and diagnostics. In-memory only in v1 (no persistence).
- Fields:
  - `request_id` (string): Unique identifier for the invocation.
  - `source_image` (Source Image): The validated input image.
  - `out_dir` (string): Destination directory for the generated project.
  - `profile_id` (string): Target board profile; MUST be `v1-baseline` in v1.
  - `options` (object): Generation options; v1 fixes the letterbox background to black.
  - `status` (enum): `created`, `validating`, `decoding`, `fitting`, `quantizing`, `writing`,
    `completed`, `failed`.
  - `diagnostics` (list): Warnings and errors collected during the run.
  - `started_at` (datetime): Start timestamp.
  - `ended_at` (datetime, nullable): End timestamp.
- Validation rules:
  - `profile_id` MUST validate against the feature 001 baseline board profile.
  - `ended_at` MUST be set when status reaches a terminal state (`completed` or `failed`).

## Entity: Generated Application Package

- Description: The output application project on disk (build files plus source code with the image
  data embedded as compile-time pixel data); compiles for simulator and controller targets.
- Fields:
  - `out_dir` (string): Project directory written by the generator.
  - `panel_ref` (string): Baseline panel reference the output targets (v1-baseline).
  - `source_meta` (object): Stable provenance (`format`, original dimensions) recorded in the
    generated README; the source path is excluded for determinism.
  - `fitted_meta` (object): `fit_width`, `fit_height`, `offset_x`, `offset_y` describing the
    letterboxed placement on the 64x32 panel.
  - `files` (list[string]): Exactly `main.cpp`, `image_data.hpp`, `README.md`.
  - `embedded_size_bytes` (integer): Size of the embedded pixel array; always 64*32*3 = 6144 bytes
    for the v1 baseline profile, so controller memory impact is constant by design.
- Validation rules:
  - The package MUST contain exactly the three documented files.
  - `main.cpp` MUST compile and run unmodified via the feature 001 application contract
    (specs/001-hub75-cpp-visualizer/contracts/cli-contract.md).
  - Generation MUST be deterministic: identical `Source Image` + options produce byte-identical
    package content.

## Relationships

- `Source Image` 1-to-1 `Generation Request`
- `Generation Request` 1-to-0..1 `Generated Application Package` (package exists only on
  `completed`)

## State Transitions

### Generation Request

- `created` -> `validating`
- `validating` -> `decoding`
- `decoding` -> `fitting`
- `fitting` -> `quantizing`
- `quantizing` -> `writing`
- `writing` -> `completed`
- any non-terminal state -> `failed` (with diagnostics; no package is written)

## Notes

- No storage/persistence layer is introduced in v1; run state exists only for the duration of the
  CLI invocation, and the durable artifact is the on-disk Generated Application Package.
