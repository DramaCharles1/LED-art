#include "run_output_formatter.hpp"

#include "error_translator.hpp"

namespace ledart::cli {

std::string format_run_failure(const std::vector<Diagnostic>& diagnostics,
                               const std::string& target) {
    std::vector<Diagnostic> all = diagnostics;
    if (!has_errors(all)) {
        all.push_back(make_error("run", "The run failed but reported no reason.", target));
    }

    std::string text;
    for (const TranslatedDiagnostic& translated : translate_diagnostics(all, target)) {
        text += format_diagnostic(translated.diagnostic);
        text += '\n';
        if (!translated.hint.empty()) {
            text += "  hint: " + translated.hint + '\n';
        }
    }
    return text;
}

} // namespace ledart::cli
