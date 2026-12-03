# Contract: v1 CLI Workflow

## Purpose
Define the external command contract for running the same C++ application code in simulator and
baseline hardware modes.

## Command Surface

### 1) Validate board profile
- Command: `ledart validate-profile --profile v1-baseline`
- Behavior:
  - Verifies selected dimensions/configuration match v1 baseline panel profile.
  - Returns non-zero exit status if profile is invalid.

### 2) Run simulator
- Command:
  `ledart run --target simulator --source <path> --entry <file> --profile v1-baseline [--frames <n>]`
- Behavior:
  - Builds and executes source in simulator mode.
  - Displays virtual HUB75 panel in a desktop window.
  - Runs until the window is closed, Escape is pressed, or SIGINT/SIGTERM is received (session ends
    `stopped`, exit code `0`). With `--frames <n>` it ends by itself after `n` frames (session
    ends `completed`).
  - Set `SDL_VIDEODRIVER=dummy` to run without a display (CI and validation scripts).
- Application contract:
  - The entry file includes `ledart_app.hpp` and defines
    `extern "C" void ledart_app_frame(ledart::Canvas&, std::uint64_t frame)` (required) and
    `extern "C" void ledart_app_setup(ledart::Canvas&)` (optional).
  - Only the entry file is compiled (C++17); headers under `--source` are on the include path.

### 3) Run hardware baseline
- Command:
  `ledart run --target hardware-baseline --source <path> --entry <file> --profile v1-baseline`
- Behavior:
  - Builds and executes same application logic for baseline controller target.
  - Drives connected baseline HUB75 panel.

### 4) Record parity sign-off
- Command:
  `ledart parity signoff --scenario <id> --sim-run <id> --hw-run <id> --result <accepted|rejected> [--notes <text>]`
- Behavior:
  - Stores explicit sign-off for each reference scenario.
  - Supports single-operator self-verification in v1.

## Input Validation Rules
- `--target` MUST be one of `simulator` or `hardware-baseline`.
- `--profile` MUST be `v1-baseline` in v1.
- `--source` MUST point to readable local source root.
- `--entry` MUST resolve under `--source`.
- `--frames`, when given, MUST be a positive integer.

## Output Contract
- Commands emit:
  - human-readable status summary to stdout,
  - structured diagnostics to stderr on failures,
  - exit code `0` on success and non-zero on failure.

## Error Contract
- Invalid profile mismatch:
  - Message includes which field mismatched baseline profile.
- Build failure:
  - Message includes build phase and a concise actionable reason.
- Runtime launch failure:
  - Message includes target and startup failure reason.
