#pragma once

#include "build_target.hpp"
#include "diagnostics.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ledart {

enum class RunStatus { Created, Building, Running, Failed, Completed, Stopped };

const char* to_string(RunStatus status);

// Failed, Completed, and Stopped end a run.
bool is_terminal(RunStatus status);

// Allowed: created->building, building->running|failed, running->completed|failed|stopped.
bool is_valid_transition(RunStatus from, RunStatus to);

struct FrameSummary {
    std::uint64_t frames_rendered{0};
};

// One simulator or hardware execution attempt.
struct RunSession {
    std::string run_id;
    BuildTarget target{BuildTarget::Simulator};
    RunStatus status{RunStatus::Created};
    std::chrono::system_clock::time_point started_at{};
    std::optional<std::chrono::system_clock::time_point> ended_at;
    std::vector<Diagnostic> diagnostics;
    FrameSummary frame_summary;

    // Moves to `next` if the transition is allowed and records `now` as ended_at when `next` is
    // terminal. Returns false and leaves the session unchanged otherwise.
    bool transition(RunStatus next, std::chrono::system_clock::time_point now);

    // `build_profile` is the profile selected for the run.
    //   target MUST align with selected build_profile.
    //   ended_at MUST be set when status transitions to terminal state.
    std::vector<Diagnostic> validate(BuildTarget build_profile) const;
};

} // namespace ledart
