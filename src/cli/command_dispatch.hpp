#pragma once

#include "build_target.hpp"
#include "parity_result.hpp"

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace ledart::cli {

inline constexpr int kExitOk = 0;
inline constexpr int kExitFailure = 1;
inline constexpr int kExitUsage = 2;

// `ledart run --target <t> --source <path> --entry <file> --profile <id> [--frames <n>]`
struct RunOptions {
    BuildTarget target{BuildTarget::Simulator};
    std::string source;
    std::string entry;
    std::string profile;
    std::uint64_t frames{0}; // 0 = run until stopped
};

// `ledart validate-profile --profile <id>`
struct ValidateProfileOptions {
    std::string profile;
};

// `ledart generate --image <path> --out <dir> [--profile v1-baseline]`
struct GenerateOptions {
    std::string image;
    std::string out;
    std::string profile{"v1-baseline"};
};

// `ledart parity signoff --scenario <id> --sim-run <id> --hw-run <id> --result <r> [--notes <t>]`
struct ParitySignoffOptions {
    std::string scenario;
    std::string sim_run;
    std::string hw_run;
    SignoffStatus result{SignoffStatus::Accepted};
    std::string notes;
};

// Command implementations. Later tasks replace the defaults; the dispatcher only parses and
// validates arguments before calling a handler.
struct CommandHandlers {
    std::function<int(const RunOptions&, std::ostream& out, std::ostream& err)> run;
    std::function<int(const ValidateProfileOptions&, std::ostream& out, std::ostream& err)>
        validate_profile;
    std::function<int(const GenerateOptions&, std::ostream& out, std::ostream& err)> generate;
    std::function<int(const ParitySignoffOptions&, std::ostream& out, std::ostream& err)>
        parity_signoff;
};

// The production handlers: `run` for both targets, `validate-profile` against the v1 baseline,
// `generate` for the image-to-app pipeline, and `parity signoff`. A handler left empty reports
// "not implemented".
CommandHandlers default_handlers();

std::string usage_text();

// Parses `args` (program name excluded), validates them against the CLI contract, and calls the
// matching handler. Human-readable status goes to `out`, diagnostics to `err`.
// Returns kExitOk, kExitFailure (validation or command failure), or kExitUsage (bad usage).
int dispatch(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
             const CommandHandlers& handlers);

} // namespace ledart::cli
