# Data Model: HUB75 C++ LED Visualizer V1

## Entity: Application Source Package
- Description: User-provided C++ application inputs used for build and run.
- Fields:
  - `package_id` (string): Stable identifier for a local source package.
  - `entry_file` (string): Relative path to the application entry source file.
  - `source_root` (string): Root directory containing application code.
  - `build_profile` (enum): `simulator` or `hardware-baseline`.
  - `updated_at` (datetime): Last modification timestamp.
- Validation rules:
  - `entry_file` MUST exist under `source_root`.
  - `build_profile` MUST be one of supported v1 target values.

## Entity: Board Profile
- Description: Declared hardware/simulator board configuration for runs.
- Fields:
  - `profile_id` (string): Profile identifier (v1 baseline only).
  - `panel_model_ref` (string): Reference token for baseline panel.
  - `controller_model_ref` (string): Reference token for baseline controller.
  - `width_px` (integer): Panel width in pixels.
  - `height_px` (integer): Panel height in pixels.
  - `chain_length` (integer): Number of chained panels.
  - `scan_mode` (string): HUB75 scan mode descriptor.
- Validation rules:
  - Values MUST match baseline panel/controller profile in v1.
  - Any non-matching dimension/configuration MUST be rejected.

## Entity: Run Session
- Description: One simulator or hardware execution attempt.
- Fields:
  - `run_id` (string): Unique run identifier.
  - `target` (enum): `simulator` or `hardware-baseline`.
  - `status` (enum): `created`, `building`, `running`, `failed`, `completed`, `stopped`.
  - `started_at` (datetime): Start timestamp.
  - `ended_at` (datetime, nullable): End timestamp.
  - `diagnostics` (list): Build/runtime warnings and errors.
  - `frame_summary` (object): Basic rendered-frame summary for run inspection.
- Validation rules:
  - `target` MUST align with selected `build_profile`.
  - `ended_at` MUST be set when status transitions to terminal state.

## Entity: Parity Result
- Description: Sign-off outcome comparing simulator and hardware behavior.
- Fields:
  - `parity_id` (string): Unique parity comparison identifier.
  - `scenario_id` (string): Reference scenario identifier.
  - `sim_run_id` (string): Linked simulator run.
  - `hw_run_id` (string): Linked hardware run.
  - `signoff_status` (enum): `accepted`, `rejected`.
  - `signed_by` (string): Reviewer identity (single operator in v1).
  - `notes` (string, optional): Brief sign-off rationale.
- Validation rules:
  - Each reference scenario MUST have an explicit sign-off status.
  - v1 allows self-sign-off by the single operator.

## Relationships
- `Application Source Package` 1-to-many `Run Session`
- `Board Profile` 1-to-many `Run Session`
- `Parity Result` links exactly one simulator `Run Session` and one hardware `Run Session`

## State Transitions

### Run Session
- `created` -> `building`
- `building` -> `running`
- `building` -> `failed`
- `running` -> `completed`
- `running` -> `failed`
- `running` -> `stopped`

### Parity Result
- implicit draft -> `accepted` or `rejected` after manual sign-off
