#include "run_session_manager.hpp"

#include <chrono>
#include <string>

namespace ledart {

namespace {

std::string make_run_id(std::uint64_t sequence) {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    // Epoch milliseconds keep ids distinct across processes; the sequence keeps them distinct
    // within one process.
    return "run-" + std::to_string(millis) + "-" + std::to_string(sequence);
}

} // namespace

const RunSession* RunSessionManager::begin(BuildTarget target) {
    if (active()) {
        return nullptr;
    }
    RunSession session;
    session.run_id = make_run_id(next_sequence_++);
    session.target = target;
    session.started_at = std::chrono::system_clock::now();
    sessions_.push_back(std::move(session));
    return &sessions_.back();
}

const RunSession* RunSessionManager::rerun() {
    if (sessions_.empty()) {
        return nullptr;
    }
    return begin(sessions_.back().target);
}

const RunSession* RunSessionManager::current() const {
    return sessions_.empty() ? nullptr : &sessions_.back();
}

bool RunSessionManager::active() const {
    return !sessions_.empty() && !is_terminal(sessions_.back().status);
}

bool RunSessionManager::advance(RunStatus next) {
    RunSession* session = mutable_current();
    return session != nullptr && session->transition(next, std::chrono::system_clock::now());
}

void RunSessionManager::record_frame() {
    if (RunSession* session = mutable_current()) {
        ++session->frame_summary.frames_rendered;
    }
}

void RunSessionManager::add_diagnostic(Diagnostic diagnostic) {
    if (RunSession* session = mutable_current()) {
        session->diagnostics.push_back(std::move(diagnostic));
    }
}

bool RunSessionManager::fail(Diagnostic diagnostic) {
    RunSession* session = mutable_current();
    if (session == nullptr || !is_valid_transition(session->status, RunStatus::Failed)) {
        return false;
    }
    session->diagnostics.push_back(std::move(diagnostic));
    return advance(RunStatus::Failed);
}

bool RunSessionManager::stop() {
    return advance(RunStatus::Stopped);
}

bool RunSessionManager::complete() {
    return advance(RunStatus::Completed);
}

RunSession* RunSessionManager::mutable_current() {
    return sessions_.empty() ? nullptr : &sessions_.back();
}

} // namespace ledart
