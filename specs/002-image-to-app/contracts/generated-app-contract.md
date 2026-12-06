# Contract: Generated Application Package

## Purpose

Define the structure and behavior contract of application projects emitted by `ledart generate`.

## Package Layout

Every generated project contains exactly:

```text
<out>/
├── main.cpp
├── image_data.hpp
└── README.md
```

## Application Contract

- `main.cpp` MUST include `ledart_app.hpp` and `image_data.hpp` and define:
  - `extern "C" void ledart_app_setup(ledart::Canvas&)` — clears the canvas, then writes the
    embedded pixels;
  - `extern "C" void ledart_app_frame(ledart::Canvas&, std::uint64_t)` — empty body (static
    display; the canvas persists between frames).
- The project MUST compile and run unmodified through the feature 001 workflow:
  `ledart run --target simulator|hardware-baseline --source <out> --entry main.cpp --profile v1-baseline`
- Only the entry file is compiled (C++17); headers under the source root are on the include path
  (feature 001 application contract).

## image_data.hpp Format

- MUST declare `constexpr int kImageWidth` and `constexpr int kImageHeight` (64 and 32 for the
  v1-baseline profile).
- MUST declare a `constexpr std::uint8_t kImagePixels[6144]` row-major RGB array covering the full
  panel; letterboxed regions are black (0,0,0).

## README.md

- MUST document: how to run the project in the simulator and on baseline hardware, source image
  provenance (format and original dimensions only; no source path), and the fitted placement.

## Determinism

- Identical input bytes and options MUST produce byte-identical project files (no timestamps).

## Compatibility Rule

- Generated projects MUST NOT depend on any generator-internal symbols; they depend only on the
  feature 001 application contract (`ledart_app.hpp`, `ledart::Canvas`).
