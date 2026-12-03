#pragma once

#include "diagnostics.hpp"

#include <string>
#include <vector>

namespace ledart {

// A diagnostic whose phase and target are always set, plus a short corrective action (empty when
// no specific advice applies).
struct TranslatedDiagnostic {
    Diagnostic diagnostic;
    std::string hint;
};

// Turns a raw build/run diagnostic (compiler output, loader errors, hook failures) into an
// actionable one: an empty phase becomes "run", an empty target becomes `default_target`, and a
// hint says what to change. The original message is kept so no detail is lost.
TranslatedDiagnostic translate_diagnostic(const Diagnostic& diagnostic,
                                          const std::string& default_target = {});

std::vector<TranslatedDiagnostic> translate_diagnostics(const std::vector<Diagnostic>& diagnostics,
                                                        const std::string& default_target = {});

} // namespace ledart
