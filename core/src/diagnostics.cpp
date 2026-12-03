#include "diagnostics.hpp"

#include <algorithm>
#include <utility>

namespace ledart {

const char* to_string(Severity severity) {
    switch (severity) {
    case Severity::Info:
        return "info";
    case Severity::Warning:
        return "warning";
    case Severity::Error:
        return "error";
    }
    return "error";
}

Diagnostic make_error(std::string phase, std::string message, std::string target) {
    return Diagnostic{Severity::Error, std::move(phase), std::move(target), std::move(message)};
}

bool has_errors(const std::vector<Diagnostic>& diagnostics) {
    return std::any_of(diagnostics.begin(), diagnostics.end(),
                       [](const Diagnostic& d) { return d.severity == Severity::Error; });
}

std::string format_diagnostic(const Diagnostic& diagnostic) {
    std::string line = to_string(diagnostic.severity);
    line += '[' + diagnostic.phase + ']';
    if (!diagnostic.target.empty()) {
        line += " target=" + diagnostic.target;
    }
    line += ": " + diagnostic.message;
    return line;
}

std::string format_diagnostics(const std::vector<Diagnostic>& diagnostics) {
    std::string text;
    for (const Diagnostic& diagnostic : diagnostics) {
        text += format_diagnostic(diagnostic);
        text += '\n';
    }
    return text;
}

} // namespace ledart
