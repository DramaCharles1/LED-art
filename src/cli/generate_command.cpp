#include "generate_command.hpp"

#include "fit_transform.hpp"
#include "image_loader.hpp"
#include "profile_validator.hpp"
#include "project_writer.hpp"
#include "quantizer.hpp"

#include <cstdint>
#include <ostream>
#include <vector>

namespace ledart::cli {

namespace {

// The pipeline stages below all report errors as ledart::Diagnostic with phase
// "generate"; the profile validator reuses the feature 001 "validation" phase.
int report_failure(const std::vector<Diagnostic>& diagnostics, std::ostream& err) {
    err << format_diagnostics(diagnostics);
    return kExitFailure;
}

} // namespace

int generate_command(const GenerateOptions& options, std::ostream& out, std::ostream& err) {
    // Profile validation reuses the feature 001 baseline validator (contract
    // "Profile mismatch" rule).
    const ProfileValidationResult profile = validate_profile_id(options.profile);
    if (!profile.valid()) {
        return report_failure(profile.diagnostics, err);
    }

    // Loader: format detection, animation and dimension rejection, alpha
    // compositing. Failure here means no output directory was touched.
    ledart::generator::LoadedImage image;
    if (std::vector<Diagnostic> diagnostics = ledart::generator::load_image(options.image, image);
        has_errors(diagnostics)) {
        return report_failure(diagnostics, err);
    }

    // Fit: aspect-preserving scale into the baseline panel with black letterbox.
    ledart::generator::FittedImage fitted;
    if (std::vector<Diagnostic> diagnostics =
            ledart::generator::fit_to_panel(image.pixels, image.width_px, image.height_px, fitted);
        has_errors(diagnostics)) {
        return report_failure(diagnostics, err);
    }

    // Quantize: nearest-color mapping to the RGB888 panel representation (FR-008).
    const std::vector<std::uint8_t> pixels = ledart::generator::quantize_to_rgb888(fitted.pixels);

    // Writer: deterministic emission of main.cpp, image_data.hpp, README.md;
    // on failure no project files remain.
    if (std::vector<Diagnostic> diagnostics =
            ledart::generator::write_project(options.out, image, fitted, pixels);
        has_errors(diagnostics)) {
        return report_failure(diagnostics, err);
    }

    // Success summary (contract "Output Contract"): detected format, original
    // dimensions, fitted placement, and the files written.
    out << "Generated v1-baseline app from '" << options.image << "'\n"
        << "  format: " << ledart::generator::to_string(image.format) << "\n"
        << "  original dimensions: " << image.width_px << " x " << image.height_px << "\n"
        << "  fitted placement: " << fitted.fit_width << " x " << fitted.fit_height << " at "
        << fitted.offset_x << "," << fitted.offset_y << "\n"
        << "  files written to '" << options.out << "':\n"
        << "    main.cpp\n"
        << "    image_data.hpp\n"
        << "    README.md\n";
    return kExitOk;
}

} // namespace ledart::cli
