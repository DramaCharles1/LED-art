# Feature Specification: Image-to-App Generator V1

**Feature Branch**: `002-image-to-app`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "It should be possible to give an image as input and a application is generated that can be used in the simulator or on a real LED board."

## Clarifications

### Session 2026-12-04

- Q: Should the v1 generator produce applications that display only a static image, or should it also support animation? → A: Static image only: the generated app displays one fixed image on the panel.
- Q: When the input image's aspect ratio does not match the target panel, how should the generator fit the image onto the panel? → A: Scale to fit preserving aspect ratio; remaining panel area is filled with a background color (letterbox).
- Q: What form should the generated application take? → A: Complete editable app project: build files plus C++ source with the image data embedded, matching the feature-001 app layout.
- Q: How should the generator map full-color image colors to the panel's limited color depth? → A: Nearest-color mapping only; no dithering in v1.
- Q: How should users invoke the generator? → A: New subcommand in the existing `ledart` CLI (e.g., `ledart generate --image <file> --out <app-dir>`).
- Q: Should the spec state that any third-party dependency used by this feature must include documented justification, maintenance assessment, and target-compatibility notes? → A: Yes — recorded as an explicit functional requirement (FR-013) plus an assumption naming stb as the v1 dependency covered by it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generate Display App from Image and Preview in Simulator (Priority: P1)

As a graphics creator, I can provide an image file, have the system generate a display application
from it, and run that application in the simulator so I can preview how the image will look on an
LED board without writing code.

**Why this priority**: This is the core value of the feature and the minimum useful outcome.

**Independent Test**: Can be fully tested by providing a valid image, running generation, then
building and running the generated application in the simulator and confirming the virtual HUB75
panel visibly renders the image.

**Acceptance Scenarios**:

1. **Given** a valid image file, **When** the user runs the generator, **Then** a complete
   display application project is produced with no manual code changes required.
2. **Given** a generated application, **When** the user builds and runs it in the simulator,
   **Then** the image appears on the virtual HUB75 panel.
3. **Given** an image whose aspect ratio differs from the target panel, **When** generation runs,
   **Then** the image is scaled to fit the panel with its aspect ratio preserved, the remaining
   panel area is letterboxed with a background color, and the full image content remains visible.

---

### User Story 2 - Run the Generated App on a Real LED Board (Priority: P2)

As a developer preparing deployment, I can build and run the same generated application on the v1
baseline controller and HUB75 panel so the image displays on physical hardware exactly as previewed.

**Why this priority**: Transferability from simulator to real board is a core product promise of
the project.

**Independent Test**: Can be tested by taking a simulator-validated generated application,
deploying it to the v1 baseline controller-and-panel pair using the documented hardware workflow,
and confirming the panel visibly displays the image.

**Acceptance Scenarios**:

1. **Given** a generated application validated in the simulator, **When** the developer builds it
   for the v1 baseline controller target and runs it, **Then** the image displays on the physical
   HUB75 panel with expected visual behavior.
2. **Given** generated code that was never hand-edited, **When** it is built for the controller
   target, **Then** the build succeeds using the same build workflow as feature 001.

---

### User Story 3 - Clear Feedback for Unusable Images (Priority: P3)

As a creator, when I provide a file that cannot be used, I get clear actionable feedback so I can
fix the input and retry without confusion.

**Why this priority**: Fast issue diagnosis is necessary for an iterative creative workflow.

**Independent Test**: Can be tested by providing corrupt or unsupported input files and confirming
the generator reports actionable errors and produces no misleading artifacts.

**Acceptance Scenarios**:

1. **Given** a corrupt or unreadable image file, **When** the user runs the generator, **Then** the
   system reports a clear error and does not generate an application.
2. **Given** an unsupported image format, **When** the user runs the generator, **Then** the system
   reports which formats are supported and exits without producing artifacts.
3. **Given** an image that cannot be represented on the target panel, **When** generation runs,
   **Then** the system reports the limiting constraint with corrective guidance.
4. **Given** an animated or multi-frame image file, **When** the user runs the generator, **Then**
   the system rejects the input with a message stating that v1 supports static images only.

---

### Edge Cases

- Images smaller or larger than the panel are scaled up or down to fit within the panel while
  preserving aspect ratio; the remaining panel area is letterboxed with a background color.
- How does the system handle images with transparency or an alpha channel?
- Animated or multi-frame input images are rejected with clear feedback (animation support is out
  of scope for v1).
- What happens when the generated application's size (embedded image data) exceeds controller
  memory limits?
- Full-color images are mapped to the panel's supported color depth using nearest-color mapping;
  banding on gradients is an accepted, documented v1 limitation (dithering is not applied in v1).
- What happens when the input image has unusual dimensions or corrupted headers?

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: System MUST accept a user-provided image file as input for application generation via
  the `ledart` command-line interface.
- **FR-002**: System MUST support at least PNG, JPEG, and BMP input formats in v1.
- **FR-003**: System MUST adapt the input image to the target panel resolution by scaling to fit
  while preserving the original aspect ratio, filling any remaining panel area with a solid
  background color (letterbox).
- **FR-004**: System MUST generate a complete, human-editable application project (build files plus
  C++ source code with the image data embedded as compile-time pixel data) that follows the feature
  001 application layout and requires no manual code changes to run.
- **FR-005**: The generated application MUST compile and run in the simulator via the feature 001
  build-and-run workflow.
- **FR-006**: The generated application MUST compile and run on the v1 baseline
  controller-and-panel target via the feature 001 hardware workflow.
- **FR-007**: System MUST provide clear, actionable error feedback when input cannot be read,
  parsed, or converted.
- **FR-008**: System MUST map input image colors to the target panel's supported color depth using
  nearest-color mapping (no dithering in v1).
- **FR-009**: System MUST provide user documentation describing input requirements, generation
  usage, simulator validation, and hardware deployment of generated applications.
- **FR-010**: System MUST include automated tests covering generation determinism,
  simulator-run validation of generated applications, and error feedback behavior.
- **FR-011**: System MUST reject animated or multi-frame input images in v1 with actionable
  feedback stating that only static images are supported.
- **FR-012**: System MUST provide a new `ledart` generation subcommand that takes an input image and
  an output location and produces the generated application project.
- **FR-013**: System MUST document justification, maintenance assessment, and target-compatibility
  notes for any third-party dependency introduced for this feature (constitution requirement).

### Key Entities *(include if feature involves data)*

- **Source Image**: The user-provided raster image plus metadata (format, dimensions, color depth)
  used as generation input.
- **Generation Request**: One invocation of the `ledart` generation subcommand, including the input
  image, target board profile, and chosen options; holds status and diagnostics.
- **Generated Application Package**: The output application project matching the feature 001 app
  layout (build files plus source code) with the image data embedded as compile-time pixel data;
  compiles for simulator and controller targets.
- **Board Profile** (shared with feature 001): The declared target panel/controller configuration;
  v1 generation targets the v1 baseline profile only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A first-time user can generate an application from a provided sample image and see it
  running in the simulator in under 10 minutes.
- **SC-002**: 100% of acceptance test images produce a generated application that compiles without
  modification for both the simulator target and the v1 baseline controller target.
- **SC-003**: 100% of generated applications pass the feature 001 example-validation gate.
- **SC-004**: At least 90% of invalid-input attempts produce actionable feedback that lets users
  identify the likely cause without external support.
- **SC-005**: 100% of released v1 generation workflows are covered by published documentation with
  verified setup and run steps.
- **SC-006**: Generation of a typical image (up to 1024x1024 pixels) completes in under 10 seconds
  on the reference development machine.

## Assumptions

- v1 generates applications for the feature 001 v1 baseline board profile only.
- v1 accepts static images only; animated or multi-frame inputs (for example, GIF) are out of scope
  and rejected with clear feedback.
- Nearest-color mapping is the v1 color-conversion policy; dithering is a documented future
  enhancement and is explicitly out of scope for v1.
- Image pixel data is embedded in the generated source code as compile-time data so the controller
  needs no runtime file system.
- Generated applications are intended to be human-readable and editable after generation.
- The generator is delivered as an extension of the existing `ledart` CLI from feature 001, not as
  a separate tool.
- The stb_image and stb_image_resize2 libraries are the v1 third-party dependencies covered by
  FR-013; their documentation records are kept in research.md.
- The letterbox background color defaults to black in v1.
- The feature 001 simulator, build system, and baseline hardware workflow are available and
  unchanged prerequisites for this feature.
