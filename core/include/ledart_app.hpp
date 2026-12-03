#pragma once

// Application-facing API. An application's entry file includes this header and defines two
// functions with C linkage; every platform adapter drives the same functions:
//
//   extern "C" void ledart_app_setup(ledart::Canvas& canvas);                      // optional
//   extern "C" void ledart_app_frame(ledart::Canvas& canvas, std::uint64_t frame); // required
//
// `ledart_app_setup` runs once before the first frame. `ledart_app_frame` runs once per frame with
// a zero-based frame index and draws the next image on `canvas`; the canvas keeps its contents
// between frames.

#include "canvas.hpp"

#include <cstdint>

namespace ledart {

inline constexpr const char* kAppSetupSymbol = "ledart_app_setup";
inline constexpr const char* kAppFrameSymbol = "ledart_app_frame";

using AppSetupFn = void (*)(Canvas&);
using AppFrameFn = void (*)(Canvas&, std::uint64_t);

} // namespace ledart
