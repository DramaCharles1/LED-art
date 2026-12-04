# Phase 0 Research: Image-to-App Generator V1

## Decision 1: Vendor stb_image and stb_image_resize2 for decode and scaling (host-only)

- Decision: Vendor the single-header `stb_image.h` and `stb_image_resize2.h` libraries under
  `third_party/stb/`, pinned to specific upstream versions, and link them only into the host
  generator build.
- Rationale: Covers the required PNG/JPEG/BMP decode (FR-002) and deterministic scaling with a
  single-file, dependency-free implementation and no system package prerequisites.
- Maintenance assessment: stb single-header libraries are widely adopted across the game and
  graphics-tooling ecosystem, with a stable API surface and regular upstream fixes; the vendored
  copies are pinned to specific upstream versions, isolating this project from upstream churn.
  Note: upstream removed `stb_image_resize2.h` from master in commit `db69a229` (2026-10-19,
  "deprecate stb_image_resize ... as they're moved"); our copy is pinned to the last revision
  containing it (`2b2e64b`, v2.18). Abandonment risk is therefore real but mitigated: the vendored
  files are self-contained, licensed public domain (Unlicense/MIT dual), and could be maintained
  in-tree if upstream went dormant; the used API surface (decode plus resize) is small.
- Target-compatibility notes: the libraries are linked only into the host generator build; nothing
  new is compiled or linked into the controller firmware, so feature 001 controller target
  compatibility is preserved.
- Alternatives considered:
  - libpng + libjpeg system libraries: correct, but adds system package prerequisites and
    packaging friction for the single supported platform.
  - SDL_image: couples generation to the simulator's rendering dependency for no gain.
  - CImg / OpenCV: heavyweight options with license and build-cost overhead for a 64x32 output.

## Decision 2: Reject animated/multi-frame inputs by explicit detection (FR-011)

- Decision: Detect animation before decoding: reject files whose magic bytes are `GIF87a`/`GIF89a`
  outright, and reject APNG by scanning PNG chunks for an `acTL` chunk. stb_image decodes only the
  first frame, so explicit detection prevents silently accepting animated inputs.
- Rationale: Satisfies FR-011 with deterministic, format-level checks instead of decoder-dependent
  behavior.
- Alternatives considered:
  - Full multi-frame parsing: rejected as out of v1 scope.
  - Decoder heuristics only: rejected because stb silently yields the first frame, violating the
    spec requirement to reject.

## Decision 3: Scale-to-fit with aspect preserved, letterboxed on black (FR-003)

- Decision: Compute a fitted size that keeps the source aspect ratio within the 64x32 baseline
  panel, upscale or downscale with `stb_image_resize2` using its default cubic (Mitchell-Netravali)
  filter, then center the result on a black-filled panel buffer.
- Rationale: Matches the clarified fit policy exactly; the cubic filter gives acceptable quality
  for both upscaling and downscaling, and the algorithm is deterministic.
- Alternatives considered:
  - Crop-to-fill and stretch-to-fill: rejected by clarification (full image must remain visible).
  - Nearest-neighbor only: rejected; visible aliasing on downscaled photos.

## Decision 4: Composite alpha onto black; nearest-color quantization; adapter owns panel depth

- Decision: Source alpha is composited onto the black background during load (output is opaque).
  Colors are mapped to the RGB888 canvas representation with nearest-color quantization (direct
  per-channel conversion; no dithering). The hardware adapter from feature 001 remains responsible
  for reducing RGB888 to the panel's PWM bit depth.
- Rationale: The shared application contract (`ledart::Canvas`) is RGB888, so the generated app
  must emit RGB888; nearest-color is the clarified v1 policy. Documented expected divergence
  (constitution Principle I): the generator does not simulate panel PWM depth reduction.
- Alternatives considered:
  - Generator-side panel bit-depth simulation: rejected; panel depth is a feature 001 adapter
    concern and would duplicate driver behavior.


## Decision 5: Enforce a documented maximum input resolution of 4096x4096

- Decision: Inputs exceeding 4096x4096 are rejected with an actionable error before decode.
- Rationale: Bounds host memory (a 4096x4096 RGBA decode is ~64 MiB) while remaining far above
  realistic panel-image sizes; keeps the SC-006 generation-time budget predictable.
- Alternatives considered:
  - No limit: rejected; a pathological image could exhaust host memory without feedback.
  - Streamed decoding: rejected as unnecessary complexity for v1.

## Decision 6: Generated app template renders the static image in setup; frame callback is a no-op

- Decision: The generated `main.cpp` includes `ledart_app.hpp` and a generated `image_data.hpp`
  header; `ledart_app_setup` clears the canvas and blits the embedded pixels; `ledart_app_frame`
  is an empty body (the canvas persists between frames, so the static image stays displayed).
- Rationale: Matches the feature 001 application contract exactly (entry file compiled with
  headers from the source root on the include path), so the generated project runs unmodified via
  `ledart run` for both targets. The embedded data is always exactly 64x32x3 = 6144 bytes, so
  controller memory impact is constant and bounded by design.
- Alternatives considered:
  - Redraw every frame: rejected; unnecessary work for a static display.
  - Runtime asset loading: rejected by clarification (compile-time embedding).

## Decision 7: Deterministic, timestamp-free generation

- Decision: The generator pipeline is a pure function of the input image and options; emitted
  files contain fixed formatting (row-major RGB pixel literals, stable template text, no
  timestamps) so identical inputs produce byte-identical output projects.
- Rationale: Required for regression testing (FR-010, SC-002) and reproducible validation.
- Alternatives considered:
  - Timestamped provenance headers: rejected; breaks byte-identical determinism, so provenance is
    written to the generated README only as stable metadata (source path is excluded).

## Decision 8: Generator library module + CLI integration

- Decision: Implement generation in a host-only `src/generator` library (image_loader,
  fit_transform, quantizer, project_writer) consumed by a new `generate` command in the existing
  `src/cli` dispatch. Validation reuses the feature 001 baseline board profile validator.
- Rationale: Keeps the feature 001 CLI as the single entry point (clarified interface), isolates
  generator logic for unit testing, and requires no changes to `core` or `platform`.
- Alternatives considered:
  - Standalone binary: rejected by clarification.
  - Logic inside `src/cli` directly: rejected; untestable at unit level and violates
    maintainability expectations.

## Clarification Resolution Summary

All technical unknowns are resolved for design:
- Library choice, scaling, color handling, animation detection, input limits, template shape,
  determinism strategy, and module placement are fixed.
- No remaining NEEDS CLARIFICATION items from the feature spec.
