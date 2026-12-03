#pragma once

#include "hub75_driver.hpp"
#include "platform_runtime.hpp"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

namespace ledart::test {

// SDL renders to an in-memory dummy display so simulator tests need no window system.
inline void use_headless_display() {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
}

// Application with the smallest valid hooks: pixel (0, 0) changes on every frame.
inline const char* kCounterApp =
    "#include \"ledart_app.hpp\"\n"
    "extern \"C\" void ledart_app_frame(ledart::Canvas& canvas, std::uint64_t frame) {\n"
    "    canvas.set_pixel(0, 0, ledart::Rgb{static_cast<std::uint8_t>(frame + 1), 0, 0});\n"
    "}\n";

inline std::uint64_t checksum(const Canvas& canvas) {
    std::uint64_t hash = 1469598103934665603ULL; // FNV-1a
    for (const Rgb& pixel : canvas.pixels()) {
        for (std::uint8_t byte : {pixel.r, pixel.g, pixel.b}) {
            hash = (hash ^ byte) * 1099511628211ULL;
        }
    }
    return hash;
}

// Platform adapter double that records what the pipeline presents.
class RecordingRuntime : public PlatformRuntime {
public:
    const char* name() const override { return "recording"; }

    bool start(const BoardProfile&, std::vector<Diagnostic>& diagnostics) override {
        if (fail_start) {
            diagnostics.push_back(make_error("run", "display unavailable"));
            return false;
        }
        ++starts;
        return true;
    }

    PresentResult present(const Canvas& canvas) override {
        width = canvas.width();
        height = canvas.height();
        checksums.push_back(checksum(canvas));
        return quit_after != 0 && checksums.size() >= quit_after ? PresentResult::QuitRequested
                                                                 : PresentResult::Continue;
    }

    void stop() override { ++stops; }

    bool fail_start{false};
    std::size_t quit_after{0}; // 0 = never ask to quit
    int starts{0};
    int stops{0};
    int width{0};
    int height{0};
    std::vector<std::uint64_t> checksums;
};

// Hub75Driver double that records what the hardware runtime pushes to the panel.
class RecordingHub75Driver : public Hub75Driver {
public:
    bool begin(const BoardProfile& profile, std::vector<Diagnostic>& diagnostics) override {
        if (fail_begin) {
            diagnostics.push_back(make_error("run", "panel not responding"));
            return false;
        }
        ++begins;
        begun_profile = profile;
        return true;
    }

    void show(const Canvas& canvas) override {
        width = canvas.width();
        height = canvas.height();
        checksums.push_back(checksum(canvas));
    }

    void end() override { ++ends; }

    bool fail_begin{false};
    int begins{0};
    int ends{0};
    int width{0};
    int height{0};
    BoardProfile begun_profile;
    std::vector<std::uint64_t> checksums;
};

// Creates a unique temporary directory and removes it on destruction.
class TempDir {
public:
    TempDir() {
        static std::atomic<int> counter{0};
        path_ = std::filesystem::temp_directory_path() /
                ("ledart-test-" + std::to_string(counter.fetch_add(1)) + "-" +
                 std::to_string(
                     std::filesystem::file_time_type::clock::now().time_since_epoch().count()));
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const { return path_; }

    void write(const std::string& relative, const std::string& content = "") const {
        const std::filesystem::path file = path_ / relative;
        std::filesystem::create_directories(file.parent_path());
        std::ofstream(file) << content;
    }

private:
    std::filesystem::path path_;
};

} // namespace ledart::test
