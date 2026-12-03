#include "build_runner.hpp"
#include "command_dispatch.hpp"
#include "hardware_runtime.hpp"
#include "profile_validator.hpp"
#include "run_session_manager.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

struct Mismatch {
    const char* field;
    void (*apply)(BoardProfile&);
};

const Mismatch kMismatches[] = {
    {"profile_id", [](BoardProfile& p) { p.profile_id = "v2"; }},
    {"controller_model_ref", [](BoardProfile& p) { p.controller_model_ref = "other"; }},
    {"panel_model_ref", [](BoardProfile& p) { p.panel_model_ref = "other"; }},
    {"width_px", [](BoardProfile& p) { p.width_px = 128; }},
    {"height_px", [](BoardProfile& p) { p.height_px = 64; }},
    {"chain_length", [](BoardProfile& p) { p.chain_length = 2; }},
    {"scan_mode", [](BoardProfile& p) { p.scan_mode = "1/8"; }},
};

} // namespace

TEST_CASE("hardware runtime accepts the baseline profile", "[hardware][profile]") {
    test::RecordingHub75Driver driver;
    HardwareRuntime runtime(driver);

    std::vector<Diagnostic> diagnostics;
    REQUIRE(runtime.start(baseline_board_profile(), diagnostics));
    CHECK(diagnostics.empty());
    CHECK(runtime.running());
    CHECK(driver.begins == 1);

    runtime.stop();
    CHECK_FALSE(runtime.running());
    CHECK(driver.ends == 1);
}

TEST_CASE("hardware runtime rejects every non-baseline field before using the panel",
          "[hardware][profile]") {
    for (const Mismatch& mismatch : kMismatches) {
        CAPTURE(mismatch.field);
        BoardProfile profile = baseline_board_profile();
        mismatch.apply(profile);

        test::RecordingHub75Driver driver;
        HardwareRuntime runtime(driver);
        std::vector<Diagnostic> diagnostics;
        CHECK_FALSE(runtime.start(profile, diagnostics));

        CHECK_FALSE(runtime.running());
        CHECK(driver.begins == 0);
        REQUIRE(has_errors(diagnostics));
        const std::string text = format_diagnostics(diagnostics);
        CHECK_THAT(text, ContainsSubstring(std::string("Field '") + mismatch.field + "'"));
        CHECK_THAT(text, ContainsSubstring("target=hardware-baseline"));
        CHECK_THAT(text, ContainsSubstring("MUST be rejected"));
    }
}

TEST_CASE("a rejected profile leaves no frame on the panel and fails the session",
          "[hardware][profile]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    ApplicationSourcePackage package;
    package.entry_file = "main.cpp";
    package.source_root = dir.path().string();
    package.build_profile = BuildTarget::HardwareBaseline;

    BoardProfile profile = baseline_board_profile();
    profile.width_px = 128;

    test::RecordingHub75Driver driver;
    HardwareRuntime runtime(driver);
    RunSessionManager sessions;
    sessions.begin(BuildTarget::HardwareBaseline);
    PipelineOptions options;
    options.max_frames = 3;
    options.frame_interval = std::chrono::milliseconds(0);

    CHECK_FALSE(BuildRunner().run(package, profile, runtime, sessions, options));

    const RunSession* session = sessions.current();
    REQUIRE(session != nullptr);
    CHECK(session->status == RunStatus::Failed);
    CHECK(session->frame_summary.frames_rendered == 0);
    CHECK(driver.begins == 0);
    CHECK(driver.checksums.empty());
    CHECK_THAT(format_diagnostics(session->diagnostics), ContainsSubstring("Field 'width_px'"));
}

TEST_CASE("run and validate-profile reject a non-baseline profile identifier",
          "[hardware][profile][cli]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    SECTION("run --target hardware-baseline") {
        std::ostringstream out;
        std::ostringstream err;
        const int code = dispatch({"run", "--target", "hardware-baseline", "--source",
                                   dir.path().string(), "--entry", "main.cpp", "--profile", "v2"},
                                  out, err, default_handlers());
        CHECK(code == kExitFailure);
        CHECK_THAT(err.str(), ContainsSubstring("target=hardware-baseline"));
        CHECK_THAT(err.str(), ContainsSubstring("profile MUST be 'v1-baseline'"));
        CHECK(out.str().empty());
    }
    SECTION("validate-profile") {
        std::ostringstream out;
        std::ostringstream err;
        const int code =
            dispatch({"validate-profile", "--profile", "v2"}, out, err, default_handlers());
        CHECK(code == kExitFailure);
        CHECK_THAT(err.str(), ContainsSubstring("Field 'profile' is 'v2'"));
        CHECK(out.str().empty());
    }
}

TEST_CASE("validate-profile accepts the baseline and prints its values", "[profile][cli]") {
    std::ostringstream out;
    std::ostringstream err;
    CHECK(dispatch({"validate-profile", "--profile", "v1-baseline"}, out, err,
                   default_handlers()) == kExitOk);
    CHECK_THAT(out.str(), ContainsSubstring("matches the v1 baseline"));
    CHECK_THAT(out.str(), ContainsSubstring("64x32"));
    CHECK_THAT(out.str(), ContainsSubstring(std::string(kBaselineControllerRef)));
    CHECK_THAT(out.str(), ContainsSubstring(std::string(kBaselinePanelRef)));
    CHECK(err.str().empty());
}

TEST_CASE("validate-profile reports one diagnostic per mismatching field", "[profile]") {
    BoardProfile profile = baseline_board_profile();
    profile.width_px = 96;
    profile.scan_mode = "1/8";

    const ProfileValidationResult result = validate_board_profile(profile);
    CHECK_FALSE(result.valid());
    const std::string text = format_diagnostics(result.diagnostics);
    CHECK_THAT(text, ContainsSubstring("Field 'width_px'"));
    CHECK_THAT(text, ContainsSubstring("Field 'scan_mode'"));
    CHECK_THAT(text, !ContainsSubstring("Field 'height_px'"));
}
