#pragma once

#include "diagnostics.hpp"
#include "fit_transform.hpp"
#include "image_loader.hpp"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace ledart::generator {

// Writes the generated application package to `out_dir` (created if missing):
// exactly main.cpp, image_data.hpp, and README.md, per
// specs/002-image-to-app/contracts/generated-app-contract.md.
// Output is deterministic: identical inputs produce byte-identical files, with
// no timestamps and no source path (research Decision 7).
// On failure the returned diagnostics are non-empty and no project files remain
// in `out_dir`; `pixels` must hold panel_width * panel_height * 3 bytes.
std::vector<Diagnostic> write_project(const std::filesystem::path& out_dir,
                                      const SourceMeta& source_meta, const FittedMeta& fitted_meta,
                                      const std::vector<std::uint8_t>& pixels);

} // namespace ledart::generator
