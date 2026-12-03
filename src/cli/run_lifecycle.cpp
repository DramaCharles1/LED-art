#include "run_lifecycle.hpp"

#include "application_source_package.hpp"
#include "profile_validator.hpp"
#include "run_output_formatter.hpp"
#include "run_session_manager.hpp"

#include <csignal>
#include <ostream>

namespace ledart::cli {

namespace {

volatile std::sig_atomic_t g_stop_requested = 0;

void handle_stop_signal(int) {
    g_stop_requested = 1;
}

} // namespace

struct ScopedStopSignal::Saved {
    struct sigaction interrupt;
    struct sigaction terminate;
};

ScopedStopSignal::ScopedStopSignal() : saved_(new Saved) {
    g_stop_requested = 0;
    struct sigaction action;
    action.sa_handler = handle_stop_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigaction(SIGINT, &action, &saved_->interrupt);
    sigaction(SIGTERM, &action, &saved_->terminate);
}

ScopedStopSignal::~ScopedStopSignal() {
    sigaction(SIGINT, &saved_->interrupt, nullptr);
    sigaction(SIGTERM, &saved_->terminate, nullptr);
    delete saved_;
}

bool ScopedStopSignal::requested() {
    return g_stop_requested != 0;
}

int execute_run(const RunOptions& options, PlatformRuntime& runtime, const BuildRunner& runner,
                std::ostream& out, std::ostream& err) {
    const std::string target = to_string(options.target);

    const std::optional<BoardProfile> profile = resolve_profile(options.profile);
    if (!profile.has_value()) {
        err << format_diagnostic(
                   make_error("validation", "Unknown profile '" + options.profile + "'.", target))
            << '\n';
        return kExitFailure;
    }

    ApplicationSourcePackage package;
    package.package_id = options.entry;
    package.entry_file = options.entry;
    package.source_root = options.source;
    package.build_profile = options.target;
    package.updated_at = std::chrono::system_clock::now();

    RunSessionManager sessions;
    const RunSession* session = sessions.begin(options.target);
    const std::string run_id = session->run_id;

    ScopedStopSignal stop_signal;
    PipelineOptions pipeline;
    pipeline.max_frames = options.frames;
    pipeline.stop_requested = [] { return ScopedStopSignal::requested(); };

    out << "Run " << run_id << ": building '" << options.entry << "' for " << target << "...\n";
    out.flush();
    runner.run(package, *profile, runtime, sessions, pipeline);

    session = sessions.current();
    if (session->status == RunStatus::Failed) {
        err << format_run_failure(session->diagnostics, target);
        out << "Run " << run_id << ": failed.\n";
        return kExitFailure;
    }

    out << "Run " << run_id << ": " << to_string(session->status) << " after "
        << session->frame_summary.frames_rendered << " frames on " << target << ".\n";
    return kExitOk;
}

} // namespace ledart::cli
