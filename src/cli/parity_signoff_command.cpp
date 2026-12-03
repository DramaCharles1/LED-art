#include "parity_signoff_command.hpp"

#include "reference_scenarios.hpp"

#include <cstdio>
#include <cstdlib>
#include <ostream>
#include <set>

namespace ledart::cli {

namespace {

std::string operator_name() {
    for (const char* variable : {"USER", "LOGNAME"}) {
        const char* value = std::getenv(variable);
        if (value != nullptr && *value != '\0') {
            return value;
        }
    }
    return "operator";
}

std::string next_parity_id(std::size_t recorded) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "parity-%03zu", recorded + 1);
    return buffer;
}

std::string join(const std::vector<std::string>& items) {
    std::string text;
    for (const std::string& item : items) {
        text += (text.empty() ? "" : ", ") + item;
    }
    return text;
}

} // namespace

int parity_signoff_command(const ParitySignoffOptions& options, const ParityStore& store,
                           std::ostream& out, std::ostream& err) {
    const ReferenceScenario* scenario = find_reference_scenario(options.scenario);
    if (scenario == nullptr) {
        err << format_diagnostic(make_error(
                   "validation", "Unknown reference scenario '" + options.scenario +
                                     "'. Known scenarios: " + join(reference_scenario_ids()) + "."))
            << '\n';
        return kExitFailure;
    }

    std::vector<Diagnostic> diagnostics;
    std::vector<ParityResult> results;
    if (!store.load(results, diagnostics)) {
        err << format_diagnostics(diagnostics);
        return kExitFailure;
    }

    ParityResult result;
    result.parity_id = next_parity_id(results.size());
    result.scenario_id = scenario->id;
    result.sim_run_id = options.sim_run;
    result.hw_run_id = options.hw_run;
    result.signoff_status = options.result;
    result.signed_by = operator_name();
    result.notes = options.notes;
    if (!store.append(result, diagnostics)) {
        err << format_diagnostics(diagnostics);
        return kExitFailure;
    }
    results.push_back(result);

    out << "Recorded " << result.parity_id << ": " << scenario->id << " "
        << to_string(options.result) << " (simulator run " << result.sim_run_id << ", hardware run "
        << result.hw_run_id << ", signed by " << result.signed_by << ") in " << store.path()
        << ".\n";

    std::set<std::string> signed_off;
    for (const ParityResult& recorded : results) {
        if (recorded.signoff_status.has_value()) {
            signed_off.insert(recorded.scenario_id);
        }
    }
    std::vector<std::string> pending;
    for (const std::string& id : reference_scenario_ids()) {
        if (signed_off.count(id) == 0) {
            pending.push_back(id);
        }
    }
    if (pending.empty()) {
        out << "Every reference scenario has a sign-off.\n";
    } else {
        out << "Scenarios still without a sign-off: " << join(pending) << ".\n";
    }
    return kExitOk;
}

int parity_signoff_command(const ParitySignoffOptions& options, std::ostream& out,
                           std::ostream& err) {
    return parity_signoff_command(options, ParityStore(default_parity_store_path()), out, err);
}

} // namespace ledart::cli
