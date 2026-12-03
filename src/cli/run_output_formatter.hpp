#pragma once

#include "diagnostics.hpp"

#include <string>
#include <vector>

namespace ledart::cli {

// Formats the stderr text for a failed command. Each diagnostic is translated into an actionable
// one and printed as `error[<phase>] target=<target>: <reason>`, followed by an indented
// `hint:` line when advice applies. `target` fills in diagnostics that name none.
//
// A failure always produces at least one error line: when `diagnostics` holds no error, a generic
// one is emitted so a failed command never ends silently.
std::string format_run_failure(const std::vector<Diagnostic>& diagnostics,
                               const std::string& target);

} // namespace ledart::cli
