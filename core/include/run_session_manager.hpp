#pragma once

#include "build_target.hpp"
#include "diagnostics.hpp"
#include "run_session.hpp"

#include <cstdint>
#include <deque>

namespace ledart {

// Owns the run sessions of one process and enforces the run lifecycle: one active run at a time,
// valid state transitions, terminal sessions kept as history, and rerun of the previous target.
class RunSessionManager {
public:
    // Starts a new session in `Created`. Returns nullptr while another run is still active.
    const RunSession* begin(BuildTarget target);

    // Starts a new session for the target of the most recent session. Returns nullptr when there
    // is no previous session or a run is still active.
    const RunSession* rerun();

    // The most recent session, or nullptr when none was begun.
    const RunSession* current() const;

    // True while the most recent session has not reached a terminal state.
    bool active() const;

    const std::deque<RunSession>& history() const { return sessions_; }

    // Applies a valid transition of the current session. Returns false otherwise.
    bool advance(RunStatus next);

    // Records one rendered frame on the current session.
    void record_frame();

    // Records `diagnostic` on the current session.
    void add_diagnostic(Diagnostic diagnostic);

    // Ends the current session as failed after recording `diagnostic`.
    bool fail(Diagnostic diagnostic);

    // Ends a running session as stopped (operator request) or completed (finished by itself).
    bool stop();
    bool complete();

private:
    RunSession* mutable_current();

    std::deque<RunSession> sessions_; // deque: references stay valid as sessions are added
    std::uint64_t next_sequence_{1};
};

} // namespace ledart
