#pragma once

#include "application_source_package.hpp"
#include "board_profile.hpp"
#include "canvas.hpp"
#include "diagnostics.hpp"
#include "ledart_app.hpp"
#include "platform_runtime.hpp"
#include "run_session_manager.hpp"

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ledart {

// How application sources are compiled.
struct BuildConfig {
    std::string compiler;                  // C++ compiler executable
    std::vector<std::string> include_dirs; // must contain ledart_app.hpp
    std::string work_dir;                  // parent of per-build directories; empty = system temp
};

// `$CXX` (when set) or the compiler this project was built with, and the core include directory.
BuildConfig default_build_config();

struct BuildResult {
    bool success{false};
    std::string artifact_path; // shared library with the application hooks
    std::string build_dir;     // scratch directory the caller removes when finished
    std::vector<Diagnostic> diagnostics;
};

// A compiled application loaded into the process. Unloads on destruction.
class AppModule {
public:
    AppModule() = default;
    ~AppModule();
    AppModule(const AppModule&) = delete;
    AppModule& operator=(const AppModule&) = delete;

    // Loads `artifact_path` and resolves the application hooks. Returns false and appends a
    // diagnostic (phase "run", `target`) when loading fails or `ledart_app_frame` is missing.
    bool load(const std::string& artifact_path, const std::string& target,
              std::vector<Diagnostic>& diagnostics);
    void unload();
    bool loaded() const { return handle_ != nullptr; }

    void setup(Canvas& canvas) const; // no-op when the application defines no setup hook
    void frame(Canvas& canvas, std::uint64_t index) const;

private:
    void* handle_{nullptr};
    AppSetupFn setup_{nullptr};
    AppFrameFn frame_{nullptr};
};

struct PipelineOptions {
    std::uint64_t max_frames{0}; // 0 = run until stopped
    std::chrono::milliseconds frame_interval{33};
    std::function<bool()> stop_requested; // polled before every frame; may be empty
};

// Shared build-run pipeline used by every target: compile the application, load it, then drive
// its hooks frame by frame through a platform adapter.
class BuildRunner {
public:
    explicit BuildRunner(BuildConfig config = default_build_config());

    // Compiles the package entry file into a shared library. Diagnostics use phase "build".
    BuildResult build(const ApplicationSourcePackage& package) const;

    // Runs `package` on `runtime` as the current session of `sessions`, which must be in `Created`.
    // The session ends `Completed` (max_frames reached), `Stopped` (stop requested or the display
    // closed), or `Failed` (diagnostics recorded on the session). Returns true unless it failed.
    bool run(const ApplicationSourcePackage& package, const BoardProfile& profile,
             PlatformRuntime& runtime, RunSessionManager& sessions,
             const PipelineOptions& options) const;

private:
    BuildConfig config_;
};

} // namespace ledart
