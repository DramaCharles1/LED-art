# Example 1: scrolling rainbow

Fills the panel with a diagonal rainbow gradient that scrolls one step every frame. It shows the
smallest useful application: a per-frame function that writes every pixel of the canvas.

## Run in the simulator

From the repository root, after `cmake -S . -B build && cmake --build build`:

```bash
./build/bin/ledart run --target simulator --source apps/examples/example1 --entry main.cpp --profile v1-baseline
```

Close the window, press Escape, or press Ctrl-C to stop. Add `--frames 60` to stop on its own after
60 frames.

## What to look for

- The gradient moves continuously and the colors wrap without a visible seam.
- Every frame differs from the previous one.

## How it is built

`main.cpp` includes `ledart_app.hpp` and defines `ledart_app_setup` and `ledart_app_frame`. The
simulator and the hardware adapter call the same two functions, so this file is also the
application code for the baseline hardware.
