#include "build_runner.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <spawn.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <utility>

extern char** environ;

#ifndef LEDART_CXX_COMPILER
#define LEDART_CXX_COMPILER "c++"
#endif
#ifndef LEDART_CORE_INCLUDE_DIR
#define LEDART_CORE_INCLUDE_DIR ""
#endif

namespace ledart {

namespace fs = std::filesystem;

namespace {

constexpr std::size_t kMaxReportedCompilerErrors = 5;

struct ProcessResult {
    int spawn_error{0}; // errno-style code when the program could not be started
    int exit_status{0}; // exit code, or 128 + signal number
};

// Runs `argv` directly (no shell, so paths are never interpreted as commands) with stdout and
// stderr captured in `log_path`.
ProcessResult run_process(const std::vector<std::string>& argv, const std::string& log_path) {
    ProcessResult result;

    std::vector<char*> raw;
    raw.reserve(argv.size() + 1);
    for (const std::string& arg : argv) {
        raw.push_back(const_cast<char*>(arg.c_str()));
    }
    raw.push_back(nullptr);

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, log_path.c_str(),
                                     O_WRONLY | O_CREAT | O_TRUNC, 0600);
    posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);

    pid_t pid = 0;
    const int rc = posix_spawnp(&pid, raw[0], &actions, nullptr, raw.data(), environ);
    posix_spawn_file_actions_destroy(&actions);
    if (rc != 0) {
        result.spawn_error = rc;
        return result;
    }

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            result.exit_status = 1;
            return result;
        }
    }
    if (WIFEXITED(status)) {
        result.exit_status = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.exit_status = 128 + WTERMSIG(status);
    } else {
        result.exit_status = 1;
    }
    return result;
}

std::vector<std::string> read_lines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    return lines;
}

// Turns compiler output into short actionable reasons: the `error:` lines, or the first line of
// output when the compiler did not label any error.
std::vector<std::string> summarize_compiler_output(const std::vector<std::string>& lines) {
    std::vector<std::string> reasons;
    for (const std::string& line : lines) {
        if (line.find("error") != std::string::npos) {
            reasons.push_back(line);
        }
    }
    if (reasons.empty() && !lines.empty()) {
        reasons.push_back(lines.front());
    }
    return reasons;
}

// Creates a unique private directory for one build.
std::string make_build_dir(const std::string& parent, std::string& error) {
    std::error_code ec;
    fs::path base = parent.empty() ? fs::temp_directory_path(ec) : fs::path(parent);
    if (ec) {
        error = "no temporary directory is available: " + ec.message();
        return {};
    }
    fs::create_directories(base, ec);
    std::string pattern = (base / "ledart-build-XXXXXX").string();
    if (mkdtemp(pattern.data()) == nullptr) {
        error = "cannot create a build directory under '" + base.string() +
                "': " + std::strerror(errno);
        return {};
    }
    return pattern;
}

void remove_dir(const std::string& dir) {
    if (!dir.empty()) {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
}

struct BuildDirCleanup {
    std::string dir;
    ~BuildDirCleanup() { remove_dir(dir); }
};

struct RuntimeStopGuard {
    PlatformRuntime& runtime;
    bool started{false};
    ~RuntimeStopGuard() {
        if (started) {
            runtime.stop();
        }
    }
};

} // namespace

BuildConfig default_build_config() {
    BuildConfig config;
    const char* cxx = std::getenv("CXX");
    config.compiler = (cxx != nullptr && *cxx != '\0') ? cxx : LEDART_CXX_COMPILER;
    if (std::strlen(LEDART_CORE_INCLUDE_DIR) != 0) {
        config.include_dirs.push_back(LEDART_CORE_INCLUDE_DIR);
    }
    return config;
}

AppModule::~AppModule() {
    unload();
}

bool AppModule::load(const std::string& artifact_path, const std::string& target,
                     std::vector<Diagnostic>& diagnostics) {
    unload();

    handle_ = dlopen(artifact_path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle_ == nullptr) {
        const char* reason = dlerror();
        diagnostics.push_back(make_error("run",
                                         std::string("Cannot load the compiled application: ") +
                                             (reason != nullptr ? reason : "unknown error"),
                                         target));
        return false;
    }

    // dlsym returns void*; converting to a function pointer is the documented POSIX usage.
    setup_ = reinterpret_cast<AppSetupFn>(dlsym(handle_, kAppSetupSymbol));
    frame_ = reinterpret_cast<AppFrameFn>(dlsym(handle_, kAppFrameSymbol));
    if (frame_ == nullptr) {
        diagnostics.push_back(
            make_error("run",
                       std::string("The application does not define '") + kAppFrameSymbol +
                           "'. Define it as: extern \"C\" void " + kAppFrameSymbol +
                           "(ledart::Canvas& canvas, std::uint64_t frame).",
                       target));
        unload();
        return false;
    }
    return true;
}

void AppModule::unload() {
    if (handle_ != nullptr) {
        dlclose(handle_);
    }
    handle_ = nullptr;
    setup_ = nullptr;
    frame_ = nullptr;
}

void AppModule::setup(Canvas& canvas) const {
    if (setup_ != nullptr) {
        setup_(canvas);
    }
}

void AppModule::frame(Canvas& canvas, std::uint64_t index) const {
    if (frame_ != nullptr) {
        frame_(canvas, index);
    }
}

BuildRunner::BuildRunner(BuildConfig config) : config_(std::move(config)) {}

BuildResult BuildRunner::build(const ApplicationSourcePackage& package) const {
    BuildResult result;
    const std::string target = to_string(package.build_profile);

    result.diagnostics = package.validate();
    if (has_errors(result.diagnostics)) {
        for (Diagnostic& diagnostic : result.diagnostics) {
            diagnostic.phase = "build";
            diagnostic.target = target;
        }
        return result;
    }

    std::string dir_error;
    result.build_dir = make_build_dir(config_.work_dir, dir_error);
    if (result.build_dir.empty()) {
        result.diagnostics.push_back(make_error("build", dir_error, target));
        return result;
    }

    const std::string artifact = (fs::path(result.build_dir) / "app.so").string();
    const std::string log = (fs::path(result.build_dir) / "compile.log").string();
    const fs::path source_root = fs::absolute(package.source_root);
    const std::string entry = (source_root / package.entry_file).string();

    std::vector<std::string> argv{config_.compiler, "-std=c++17", "-shared",
                                  "-fPIC",          "-O2",        "-fdiagnostics-color=never"};
    for (const std::string& include_dir : config_.include_dirs) {
        argv.push_back("-I" + include_dir);
    }
    argv.push_back("-I" + source_root.string());
    argv.push_back(entry);
    argv.push_back("-o");
    argv.push_back(artifact);

    const ProcessResult process = run_process(argv, log);
    if (process.spawn_error != 0) {
        result.diagnostics.push_back(
            make_error("build",
                       "Cannot start the C++ compiler '" + config_.compiler +
                           "': " + std::strerror(process.spawn_error) +
                           ". Install a C++17 compiler or set CXX to its path.",
                       target));
        return result;
    }
    if (process.exit_status != 0) {
        const std::vector<std::string> reasons = summarize_compiler_output(read_lines(log));
        const std::string prefix = "Compilation of '" + package.entry_file + "' failed";
        if (reasons.empty()) {
            result.diagnostics.push_back(make_error("build",
                                                    prefix + " (compiler exit status " +
                                                        std::to_string(process.exit_status) + ").",
                                                    target));
        }
        for (std::size_t i = 0; i < reasons.size() && i < kMaxReportedCompilerErrors; ++i) {
            result.diagnostics.push_back(make_error("build", prefix + ": " + reasons[i], target));
        }
        if (reasons.size() > kMaxReportedCompilerErrors) {
            result.diagnostics.push_back(
                make_error("build",
                           "(" + std::to_string(reasons.size() - kMaxReportedCompilerErrors) +
                               " more compiler errors not shown)",
                           target));
        }
        return result;
    }

    result.success = true;
    result.artifact_path = artifact;
    return result;
}

bool BuildRunner::run(const ApplicationSourcePackage& package, const BoardProfile& profile,
                      PlatformRuntime& runtime, RunSessionManager& sessions,
                      const PipelineOptions& options) const {
    const std::string target = to_string(package.build_profile);
    if (!sessions.advance(RunStatus::Building)) {
        return false;
    }

    // Destruction order (reverse of declaration): stop the display, unload the application, then
    // delete the build directory it was loaded from.
    BuildDirCleanup cleanup;
    AppModule module;
    RuntimeStopGuard display{runtime};

    BuildResult built = build(package);
    cleanup.dir = built.build_dir;
    if (!built.success) {
        for (Diagnostic& diagnostic : built.diagnostics) {
            sessions.add_diagnostic(std::move(diagnostic));
        }
        sessions.advance(RunStatus::Failed);
        return false;
    }

    std::vector<Diagnostic> diagnostics;
    if (!module.load(built.artifact_path, target, diagnostics) ||
        !runtime.start(profile, diagnostics)) {
        for (Diagnostic& diagnostic : diagnostics) {
            if (diagnostic.target.empty()) {
                diagnostic.target = target;
            }
            sessions.add_diagnostic(std::move(diagnostic));
        }
        sessions.advance(RunStatus::Failed);
        return false;
    }
    display.started = true;

    sessions.advance(RunStatus::Running);
    Canvas canvas(profile.width_px * profile.chain_length, profile.height_px);

    auto fail_run = [&](const std::string& reason) {
        sessions.fail(make_error("run", reason, target));
        return false;
    };

    try {
        module.setup(canvas);
    } catch (const std::exception& e) {
        return fail_run(std::string("The application setup hook threw: ") + e.what());
    } catch (...) {
        return fail_run("The application setup hook threw an unknown exception.");
    }

    auto next_frame_at = std::chrono::steady_clock::now();
    for (std::uint64_t index = 0;; ++index) {
        if (options.stop_requested && options.stop_requested()) {
            sessions.stop();
            return true;
        }

        try {
            module.frame(canvas, index);
        } catch (const std::exception& e) {
            return fail_run("The application frame hook threw on frame " + std::to_string(index) +
                            ": " + e.what());
        } catch (...) {
            return fail_run("The application frame hook threw an unknown exception on frame " +
                            std::to_string(index) + ".");
        }

        const PresentResult presented = runtime.present(canvas);
        sessions.record_frame();

        if (presented == PresentResult::QuitRequested) {
            sessions.stop();
            return true;
        }
        if (options.max_frames != 0 && index + 1 >= options.max_frames) {
            sessions.complete();
            return true;
        }

        if (options.frame_interval.count() > 0) {
            next_frame_at += options.frame_interval;
            const auto now = std::chrono::steady_clock::now();
            if (next_frame_at < now) {
                next_frame_at = now; // running behind: do not burst to catch up
            } else {
                std::this_thread::sleep_until(next_frame_at);
            }
        }
    }
}

} // namespace ledart
