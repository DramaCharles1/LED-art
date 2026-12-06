# Tasks: Image-to-App Generator V1

**Input**: Design documents from `specs/002-image-to-app/`

**Prerequisites**: plan.md (required), spec.md (required for user stories), research.md, data-model.md, contracts/

**Tests**: Included — the spec requires automated tests (FR-010) and the constitution (Principle III) mandates test coverage for new features. Test tasks are written first per story.

**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3)
- Include exact file paths in descriptions

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization and basic structure

- [X] T001 Vendor stb_image.h and stb_image_resize2.h (pinned upstream versions, license headers intact) into third_party/stb/, add a host-only INTERFACE library target `ledart::stb` (include dir third_party/stb) in cmake/Dependencies.cmake, and verify research.md Decision 1 records all three FR-013 dependency documentation elements (justification, maintenance assessment, target-compatibility notes)
- [X] T002 [P] Create test image fixtures in tests/fixtures/images/: sample.png, sample.jpg, sample.bmp (tiny, known pixels), corrupt.png (truncated file), animated.gif (GIF89a magic), apng.png (valid PNG containing an acTL chunk), oversized.png (valid PNG whose IHDR declares width 5000), unsupported.dat (unknown magic bytes)
- [X] T003 Create src/generator/ library skeleton: src/generator/CMakeLists.txt (STATIC lib ledart_generator, C++17, links ledart::stb and ledart::core) plus empty include/ and src/ dirs; register `src/generator` in the component foreach list in CMakeLists.txt
- [X] T004 [P] Extend tests/CMakeLists.txt following the existing pattern to register the new test directories tests/unit/generator/ and tests/integration/generator/

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Generator pipeline library that MUST exist before any user story work

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [X] T005 Implement image loading in src/generator/include/image_loader.hpp and src/generator/src/image_loader.cpp: read file, detect format by magic bytes (png/jpeg/bmp enum from data-model.md, not extension), reject GIF87a/GIF89a and PNG acTL-chunk inputs (FR-011), reject dimensions >4096x4096 via stbi_info before full decode, decode RGBA via stb_image, composite alpha onto black, return pixel buffer + metadata; report errors as ledart::Diagnostic with messages per contracts/cli-generate-contract.md Error Contract
- [X] T006 Implement fit transform in src/generator/include/fit_transform.hpp and src/generator/src/fit_transform.cpp: using ledart::baseline_board_profile() (64x32), compute fitted size preserving aspect ratio, resize with stb_image_resize2 default cubic filter, center result in a black-filled 64x32 panel buffer; output fitted_meta (fit_width, fit_height, offset_x, offset_y) per data-model.md
- [X] T007 Implement quantizer in src/generator/include/quantizer.hpp and src/generator/src/quantizer.cpp: nearest-color per-channel mapping to the RGB888 panel representation (FR-008, no dithering), deterministic
- [X] T008 Implement project writer in src/generator/include/project_writer.hpp and src/generator/src/project_writer.cpp: write_project(out_dir, source_meta, fitted_meta, pixels) emits exactly main.cpp, image_data.hpp, README.md per contracts/generated-app-contract.md (constexpr kImageWidth/kImageHeight, kImagePixels[6144] row-major RGB, letterbox black); deterministic with no timestamps; creates out_dir; on failure writes no files
- [X] T009 [P] Write unit tests in tests/unit/generator/test_image_loader.cpp: unsupported magic, corrupt file, animated GIF rejection, APNG acTL rejection, oversized-dimension rejection, alpha compositing to black, success decode of PNG/JPEG/BMP fixtures
- [X] T010 [P] Write unit tests in tests/unit/generator/test_fit_quantize.cpp: aspect preservation, centering offsets, letterbox black fill, up/downscale determinism, nearest-color values against fixtures
- [X] T011 [P] Write unit tests in tests/unit/generator/test_project_writer.cpp: byte-identical output across two writes, file set exactly {main.cpp, image_data.hpp, README.md}, image_data.hpp values match input pixels row-major

**Checkpoint**: Generator library foundation ready — user story implementation can now begin

---

## Phase 3: User Story 1 - Generate Display App from Image and Preview in Simulator (Priority: P1) 🎯 MVP

**Goal**: A user can run `ledart generate --image <file> --out <dir>` and get a complete application project that compiles and runs unmodified in the simulator, showing the letterboxed image.

**Independent Test**: Run the generator on a valid image, then `ledart run --target simulator --source <out> --entry main.cpp --profile v1-baseline` and confirm the virtual HUB75 panel visibly renders the image (headless: `SDL_VIDEODRIVER=dummy --frames 5`, exit code 0).

### Tests for User Story 1 ⚠️

> **NOTE: Write these tests FIRST, ensure they FAIL before implementation**

- [X] T012 [US1] Write integration test in tests/integration/generator/test_generate_and_run_simulator.cpp: generate from tests/fixtures/images/sample.png into a temp dir, then invoke the simulator run pipeline (`--target simulator --frames 5` with SDL_VIDEODRIVER=dummy) and assert exit code 0 and a completed run (spec US1 acceptance scenarios 1-2)

### Implementation for User Story 1

- [X] T013 [US1] Add GenerateOptions struct (image, out, profile) and a generate handler slot to the CommandHandlers struct in src/cli/command_dispatch.hpp, following the existing RunOptions pattern
- [X] T014 [US1] Implement src/cli/generate_command.hpp and src/cli/generate_command.cpp: parse `--image <path> --out <dir> [--profile v1-baseline]`, validate profile via ledart baseline validator, run loader -> fit -> quantize -> writer pipeline, print stdout summary (format, original dimensions, fitted placement, files written) and stderr diagnostics per contracts/cli-generate-contract.md, return kExitOk/kExitFailure/kExitUsage
- [X] T015 [US1] Wire the generate handler into parsing and default_handlers() in src/cli/command_dispatch.cpp, register generate_command.cpp in src/cli/CMakeLists.txt, and add the generate command to usage_text()
- [X] T016 [US1] Write unit tests in tests/unit/generator/test_cli_generate.cpp: success-path stdout summary content, unknown flag returns kExitUsage

**Checkpoint**: User Story 1 fully functional and independently testable (MVP)

---

## Phase 4: User Story 2 - Run the Generated App on a Real LED Board (Priority: P2)

**Goal**: A generated application builds and runs on the v1 baseline controller and HUB75 panel using the same feature 001 hardware workflow, exactly as previewed.

**Independent Test**: Take a simulator-validated generated app, build it for the v1 baseline controller target and deploy it; the physical HUB75 panel displays the image.

### Implementation for User Story 2

- [X] T017 [US2] Add parity test in tests/parity/test_generated_app_controller_build.cpp (mirroring tests/parity/test_examples_compile_and_run_simulator.cpp): build a generated fixture app for the hardware-baseline target path and assert the build succeeds with unmodified generated code (spec US2 acceptance scenario 2)
- [X] T018 [US2] Add a generated static-image reference scenario to the reference scenario catalog in core/include/reference_scenarios.hpp and core/src/reference_scenarios.cpp so parity sign-off can be recorded for a generated image app (reuses feature 001 parity workflow)
- [X] T019 [US2] Document hardware deployment of generated apps in docs/hardware/baseline-deployment.md: build and flash steps for a generated project plus expected visual outcome (FR-006, FR-009)

**Checkpoint**: User Stories 1 AND 2 both work independently

---

## Phase 5: User Story 3 - Clear Feedback for Unusable Images (Priority: P3)

**Goal**: Every invalid input produces actionable feedback and no misleading artifacts, so users can fix inputs and retry.

**Independent Test**: Provide corrupt, unsupported, animated, oversized, and unwritable-destination inputs and confirm non-zero exits, contract-compliant stderr messages, and no files written.

### Tests for User Story 3 ⚠️

- [ ] T020 [US3] Write error-path tests in tests/unit/generator/test_generate_error_paths.cpp covering each contracts/cli-generate-contract.md Error Contract case: missing file, unsupported format (lists supported formats), animated input (static-only message), dimension limit (includes limit), unwritable out dir, profile mismatch — assert non-zero exit, stderr contains the contract message, and the out dir contains no files

### Implementation for User Story 3

- [ ] T021 [US3] Harden src/cli/generate_command.cpp error handling: map every loader/writer diagnostic to the contract error messages, and guarantee no partial artifacts on failure (write to a temp location and move into place only on success)

**Checkpoint**: All three user stories independently functional

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

- [ ] T022 [P] Add an image-to-app chapter to the v1 manual in docs/manual/: input requirements, generate usage, simulator validation, hardware deployment of generated apps (FR-009, constitution Principle IV)
- [ ] T023 [P] Extend scripts/validation/validate_examples_simulator.sh (the `example-validation` CI gate) to generate a sample app into a known location and validate it compiles and runs in the simulator, enforcing SC-003
- [ ] T024 Run the full quickstart.md validation end-to-end (build, generate, simulator run, error paths, ctest) and fix any discrepancies
- [ ] T025 Verify SC-006 performance: generation of a 1024x1024 test image completes in under 10 seconds on the reference machine; optimize or document if not
- [ ] T026 Run scripts/dev/format.sh and static analysis, then confirm all CI gates pass (formatting, static-analysis, simulator build/test, controller-board build/test)

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies - can start immediately
- **Foundational (Phase 2)**: Depends on Setup completion - BLOCKS all user stories
- **User Stories (Phase 3+)**: All depend on Foundational phase completion
  - User stories can then proceed in parallel (if staffed)
  - Or sequentially in priority order (P1 → P2 → P3)
- **Polish (Final Phase)**: Depends on all desired user stories being complete

### User Story Dependencies

- **User Story 1 (P1)**: Can start after Foundational (Phase 2) - no dependencies on other stories
- **User Story 2 (P2)**: Can start after Foundational (Phase 2); T017/T018 depend on US1's generate command existing
- **User Story 3 (P3)**: Can start after Foundational (Phase 2); depends on US1's generate command for CLI-level tests

### Within Each User Story

- Tests MUST be written and FAIL before implementation
- Generator library modules (T005-T008) before CLI command (T014)
- CLI command before error-path hardening (T021)
- Story complete before moving to next priority

### Parallel Opportunities

- All Setup tasks marked [P] can run in parallel
- All Foundational tasks marked [P] can run in parallel (within Phase 2)
- Once Foundational completes, US1/US2/US3 implementation can proceed in parallel by different developers
- Test tasks within a story marked [P] can run in parallel

---

## Parallel Example: Foundational Phase

```bash
# Launch all test tasks for the generator library together:
Task: "Write unit tests in tests/unit/generator/test_image_loader.cpp: ..."
Task: "Write unit tests in tests/unit/generator/test_fit_quantize.cpp: ..."
Task: "Write unit tests in tests/unit/generator/test_project_writer.cpp: ..."

# Launch generator library module implementations together:
Task: "Implement image loading in src/generator/include/image_loader.hpp ..."
Task: "Implement fit transform in src/generator/include/fit_transform.hpp ..."
Task: "Implement quantizer in src/generator/include/quantizer.hpp ..."
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Setup
2. Complete Phase 2: Foundational (CRITICAL - blocks all stories)
3. Complete Phase 3: User Story 1
4. **STOP and VALIDATE**: Test User Story 1 independently per its Independent Test
5. Deploy/demo if ready

### Incremental Delivery

1. Complete Setup + Foundational → Generator library ready
2. Add User Story 1 → Test independently → Deploy/Demo (MVP!)
3. Add User Story 2 → Test independently → Deploy/Demo (hardware parity)
4. Add User Story 3 → Test independently → Deploy/Demo (robust error feedback)
5. Each story adds value without breaking previous stories

### Parallel Team Strategy

With multiple developers:

1. Team completes Setup + Foundational together
2. Once Foundational is done:
   - Developer A: User Story 1 (CLI command + integration test)
   - Developer B: User Story 3 (error-path tests against T009 contracts)
   - Developer C: User Story 2 prep (fixture app build script)
3. Stories complete and integrate independently

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- Each user story should be independently completable and testable
- Verify tests fail before implementing
- Commit after each task or logical group
- Stop at any checkpoint to validate story independently
- Avoid: vague tasks, same file conflicts, cross-story dependencies that break independence

