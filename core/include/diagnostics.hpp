#pragma once

#include <string>
#include <vector>

namespace ledart {

enum class Severity { Info, Warning, Error };

// One actionable message. `phase` names the workflow step (for example "usage",
// "validation", "build", "run"); `target` names the run target when one applies.
struct Diagnostic {
    Severity severity{Severity::Error};
    std::string phase;
    std::string target;
    std::string message;
};

const char* to_string(Severity severity);

Diagnostic make_error(std::string phase, std::string message, std::string target = {});

bool has_errors(const std::vector<Diagnostic>& diagnostics);

// Single line: `error[phase] target=<target>: message` (target omitted when empty).
std::string format_diagnostic(const Diagnostic& diagnostic);

// One formatted diagnostic per line, each terminated by a newline.
std::string format_diagnostics(const std::vector<Diagnostic>& diagnostics);

} // namespace ledart
