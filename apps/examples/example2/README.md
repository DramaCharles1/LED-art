# Example 2: bouncing ball

An orange ball bounces around the panel and leaves a fading trail. It shows an application that
keeps state on the canvas between frames: each frame dims the previous image, then draws the ball
at its new position.

## Run in the simulator

From the repository root, after `cmake -S . -B build && cmake --build build`:

```bash
./build/bin/ledart run --target simulator --source apps/examples/example2 --entry main.cpp --profile v1-baseline
```

Close the window, press Escape, or press Ctrl-C to stop. Add `--frames 60` to stop on its own after
60 frames.

## What to look for

- The ball reverses direction at every edge and never leaves the panel.
- The trail fades smoothly behind the ball.

## How it is built

`main.cpp` includes `ledart_app.hpp` and defines `ledart_app_setup` and `ledart_app_frame`. The
simulator and the hardware adapter call the same two functions, so this file is also the
application code for the baseline hardware.
