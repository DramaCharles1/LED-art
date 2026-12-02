# Data Model: Example App Validation

## Entity: Example Application
- Description: A simulator-targeted sample application used in done validation.
- Fields:
  - `example_id` (string): Stable identifier (for example `example-01`, `example-02`).
  - `name` (string): Human-readable example name.
  - `source_path` (string): Location of example source.
  - `entry_point` (string): Entry file or launch target.
  - `expected_output_summary` (string): Brief expected simulator behavior.
- Validation rules:
  - Exactly two examples are required in v1 scope.
  - Each example MUST have documented compile and run steps.

## Entity: Validation Run
- Description: One execution of done-gate validation over both examples.
- Fields:
  - `validation_run_id` (string): Unique validation run identifier.
  - `started_at` (datetime): Start timestamp.
  - `ended_at` (datetime): End timestamp.
  - `executor` (string): Operator identity.
  - `status` (enum): `running`, `passed`, `failed`.
  - `results` (list of `Example Validation Result`): Per-example outcomes.
- Validation rules:
  - A run can be `passed` only when both example results pass compile and run checks.
  - Failure MUST include at least one per-example failure reason.

## Entity: Example Validation Result
- Description: Compile/run outcome for one example within a validation run.
- Fields:
  - `example_id` (string): Linked example identifier.
  - `compile_status` (enum): `passed`, `failed`.
  - `run_status` (enum): `passed`, `failed`.
  - `failed_step` (string, nullable): Failing step label if failed.
  - `failure_message` (string, nullable): Actionable failure explanation.
- Validation rules:
  - `run_status` cannot be `passed` if `compile_status` is `failed`.
  - Any failed status MUST provide actionable `failure_message`.

## Entity: Done Criteria Record
- Description: A completion checkpoint tied to a candidate change.
- Fields:
  - `record_id` (string): Unique checkpoint identifier.
  - `candidate_ref` (string): Change/build reference.
  - `validation_run_id` (string): Linked validation run.
  - `done_status` (enum): `eligible`, `blocked`.
  - `recorded_at` (datetime): Checkpoint timestamp.
- Validation rules:
  - `done_status` is `eligible` only when linked validation run is `passed`.

## Relationships
- `Validation Run` 1-to-many `Example Validation Result`
- `Example Application` 1-to-many `Example Validation Result`
- `Done Criteria Record` links to exactly one `Validation Run`

## State Transitions

### Validation Run
- `running` -> `passed`
- `running` -> `failed`

### Done Criteria Record
- implicit draft -> `eligible` or `blocked`
