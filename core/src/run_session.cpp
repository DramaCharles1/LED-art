#include "run_session.hpp"

namespace ledart {

const char* to_string(RunStatus status) {
    switch (status) {
    case RunStatus::Created:
        return "created";
    case RunStatus::Building:
        return "building";
    case RunStatus::Running:
        return "running";
    case RunStatus::Failed:
        return "failed";
    case RunStatus::Completed:
        return "completed";
    case RunStatus::Stopped:
        return "stopped";
    }
    return "unknown";
}

bool is_terminal(RunStatus status) {
    return status == RunStatus::Failed || status == RunStatus::Completed ||
           status == RunStatus::Stopped;
}

bool is_valid_transition(RunStatus from, RunStatus to) {
    switch (from) {
    case RunStatus::Created:
        return to == RunStatus::Building;
    case RunStatus::Building:
        return to == RunStatus::Running || to == RunStatus::Failed;
    case RunStatus::Running:
        return to == RunStatus::Completed || to == RunStatus::Failed || to == RunStatus::Stopped;
    case RunStatus::Failed:
    case RunStatus::Completed:
    case RunStatus::Stopped:
        return false;
    }
    return false;
}

bool RunSession::transition(RunStatus next, std::chrono::system_clock::time_point now) {
    if (!is_valid_transition(status, next)) {
        return false;
    }
    status = next;
    if (is_terminal(next)) {
        ended_at = now;
    }
    return true;
}

std::vector<Diagnostic> RunSession::validate(BuildTarget build_profile) const {
    std::vector<Diagnostic> diagnostics;

    if (target != build_profile) {
        diagnostics.push_back(make_error(
            "validation",
            std::string("target MUST align with selected build_profile. Run target is '") +
                to_string(target) + "' but build_profile is '" + to_string(build_profile) + "'.",
            to_string(target)));
    }
    if (is_terminal(status) && !ended_at.has_value()) {
        diagnostics.push_back(make_error(
            "validation",
            std::string(
                "ended_at MUST be set when status transitions to terminal state. Status '") +
                to_string(status) + "' has no ended_at.",
            to_string(target)));
    }
    return diagnostics;
}

} // namespace ledart
