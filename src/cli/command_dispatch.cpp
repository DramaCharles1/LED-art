#include "command_dispatch.hpp"

#include "application_source_package.hpp"
#include "diagnostics.hpp"
#include "generate_command.hpp"
#include "parity_signoff_command.hpp"
#include "profile_validator.hpp"
#include "run_hardware_command.hpp"
#include "run_output_formatter.hpp"
#include "run_simulator_command.hpp"
#include "validate_profile_command.hpp"

#include <charconv>
#include <map>
#include <ostream>
#include <set>

namespace ledart::cli {

namespace {

using FlagMap = std::map<std::string, std::string>;

int usage_error(std::ostream& err, const std::string& message) {
    err << format_diagnostic(make_error("usage", message)) << '\n' << usage_text();
    return kExitUsage;
}

int not_implemented(std::ostream& err, const std::string& command, const std::string& target = {}) {
    err << format_diagnostic(
               make_error("run", "Command '" + command + "' is not implemented yet.", target))
        << '\n';
    return kExitFailure;
}

// Parses `--name value` pairs from args[start..]. Returns an empty string on success, otherwise a
// description of the problem.
std::string parse_flags(const std::vector<std::string>& args, std::size_t start,
                        const std::set<std::string>& required,
                        const std::set<std::string>& optional, FlagMap& flags) {
    for (std::size_t i = start; i < args.size(); ++i) {
        const std::string& name = args[i];
        if (required.count(name) == 0 && optional.count(name) == 0) {
            return "Unknown argument '" + name + "'.";
        }
        if (i + 1 >= args.size()) {
            return "Option '" + name + "' requires a value.";
        }
        if (!flags.emplace(name, args[i + 1]).second) {
            return "Option '" + name + "' was given more than once.";
        }
        ++i;
    }
    for (const std::string& name : required) {
        if (flags.count(name) == 0) {
            return "Missing required option '" + name + "'.";
        }
    }
    return {};
}

int dispatch_run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
                 const CommandHandlers& handlers) {
    FlagMap flags;
    const std::string problem =
        parse_flags(args, 1, {"--target", "--source", "--entry", "--profile"}, {"--frames"}, flags);
    if (!problem.empty()) {
        return usage_error(err, problem);
    }

    const std::optional<BuildTarget> target = parse_build_target(flags["--target"]);
    if (!target.has_value()) {
        return usage_error(err, "--target MUST be one of simulator or hardware-baseline. Got '" +
                                    flags["--target"] + "'.");
    }

    RunOptions options;
    options.target = *target;
    options.source = flags["--source"];
    options.entry = flags["--entry"];
    options.profile = flags["--profile"];
    if (flags.count("--frames") != 0) {
        const std::string& text = flags["--frames"];
        const auto [end, ec] =
            std::from_chars(text.data(), text.data() + text.size(), options.frames);
        if (ec != std::errc() || end != text.data() + text.size() || options.frames == 0) {
            return usage_error(err, "--frames MUST be a positive integer. Got '" + text + "'.");
        }
    }

    std::vector<Diagnostic> diagnostics = validate_profile_id(options.profile).diagnostics;

    ApplicationSourcePackage package;
    package.entry_file = options.entry;
    package.source_root = options.source;
    package.build_profile = options.target;
    for (Diagnostic& diagnostic : package.validate()) {
        diagnostics.push_back(std::move(diagnostic));
    }

    if (has_errors(diagnostics)) {
        err << format_run_failure(diagnostics, to_string(options.target));
        return kExitFailure;
    }

    if (!handlers.run) {
        return not_implemented(err, "run", to_string(options.target));
    }
    return handlers.run(options, out, err);
}

int dispatch_validate_profile(const std::vector<std::string>& args, std::ostream& out,
                              std::ostream& err, const CommandHandlers& handlers) {
    FlagMap flags;
    const std::string problem = parse_flags(args, 1, {"--profile"}, {}, flags);
    if (!problem.empty()) {
        return usage_error(err, problem);
    }

    ValidateProfileOptions options;
    options.profile = flags["--profile"];
    if (!handlers.validate_profile) {
        return not_implemented(err, "validate-profile");
    }
    return handlers.validate_profile(options, out, err);
}

int dispatch_generate(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
                      const CommandHandlers& handlers) {
    FlagMap flags;
    const std::string problem = parse_flags(args, 1, {"--image", "--out"}, {"--profile"}, flags);
    if (!problem.empty()) {
        return usage_error(err, problem);
    }

    GenerateOptions options;
    options.image = flags["--image"];
    options.out = flags["--out"];
    if (flags.count("--profile") != 0) {
        options.profile = flags["--profile"];
    }
    if (!handlers.generate) {
        return not_implemented(err, "generate");
    }
    return handlers.generate(options, out, err);
}

int dispatch_parity(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
                    const CommandHandlers& handlers) {
    if (args.size() < 2 || args[1] != "signoff") {
        return usage_error(err, "Expected 'parity signoff'.");
    }

    FlagMap flags;
    const std::string problem = parse_flags(
        args, 2, {"--scenario", "--sim-run", "--hw-run", "--result"}, {"--notes"}, flags);
    if (!problem.empty()) {
        return usage_error(err, problem);
    }

    const std::optional<SignoffStatus> result = parse_signoff_status(flags["--result"]);
    if (!result.has_value()) {
        return usage_error(err, "--result MUST be accepted or rejected. Got '" + flags["--result"] +
                                    "'.");
    }

    ParitySignoffOptions options;
    options.scenario = flags["--scenario"];
    options.sim_run = flags["--sim-run"];
    options.hw_run = flags["--hw-run"];
    options.result = *result;
    options.notes = flags.count("--notes") != 0 ? flags["--notes"] : std::string();
    if (!handlers.parity_signoff) {
        return not_implemented(err, "parity signoff");
    }
    return handlers.parity_signoff(options, out, err);
}

} // namespace

CommandHandlers default_handlers() {
    CommandHandlers handlers;
    handlers.run = [](const RunOptions& options, std::ostream& out, std::ostream& err) {
        if (options.target == BuildTarget::Simulator) {
            return run_simulator_command(options, out, err);
        }
        return run_hardware_command(options, out, err);
    };
    handlers.validate_profile = validate_profile_command;
    handlers.generate = generate_command;
    handlers.parity_signoff = [](const ParitySignoffOptions& options, std::ostream& out,
                                 std::ostream& err) {
        return parity_signoff_command(options, out, err);
    };
    return handlers;
}

std::string usage_text() {
    return "Usage:\n"
           "  ledart validate-profile --profile v1-baseline\n"
           "  ledart run --target <simulator|hardware-baseline> --source <path> --entry <file>\n"
           "             --profile v1-baseline [--frames <n>]\n"
           "  ledart generate --image <path> --out <dir> [--profile v1-baseline]\n"
           "  ledart parity signoff --scenario <id> --sim-run <id> --hw-run <id>\n"
           "             --result <accepted|rejected> [--notes <text>]\n";
}

int dispatch(const std::vector<std::string>& args, std::ostream& out, std::ostream& err,
             const CommandHandlers& handlers) {
    if (args.empty()) {
        return usage_error(err, "No command given.");
    }
    const std::string& command = args[0];
    if (command == "help" || command == "--help" || command == "-h") {
        out << usage_text();
        return kExitOk;
    }
    if (command == "run") {
        return dispatch_run(args, out, err, handlers);
    }
    if (command == "validate-profile") {
        return dispatch_validate_profile(args, out, err, handlers);
    }
    if (command == "generate") {
        return dispatch_generate(args, out, err, handlers);
    }
    if (command == "parity") {
        return dispatch_parity(args, out, err, handlers);
    }
    return usage_error(err, "Unknown command '" + command + "'.");
}

} // namespace ledart::cli
