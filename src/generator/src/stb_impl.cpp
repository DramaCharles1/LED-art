// Single implementation translation unit for the vendored stb headers (see
// third_party/stb/README.md and specs/002-image-to-app/research.md Decision 1).
// Keeping the heavy implementations here means they are compiled exactly once;
// consumers include the headers without the implementation macros.

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"
