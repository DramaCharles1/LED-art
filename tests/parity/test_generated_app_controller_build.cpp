#include "command_dispatch.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

// User Story 2 (specs/002-image-to-app/spec.md): the same generated application that was
// validated in the simulator builds for the v1 baseline controller target without any
// hand-editing (acceptance scenario 2). The committed fixture under
// apps/examples/generated-image is generator output and must never be edited by hand.

namespace {

std::map<std::string, std::string> read_files(const std::filesystem::path& dir) {
    std::map<std::string, std::string> contents;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        std::ifstream file(entry.path(), std::ios::binary);
        contents[entry.path().filename().string()] =
            std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }
    return contents;
}

} // namespace

TEST_CASE("generated fixture app builds for the hardware-baseline target",
          "[parity][generated-app]") {
    const std::string source =
        (std::filesystem::path(LEDART_EXAMPLES_DIR) / "generated-image").string();

    std::ostringstream out;
    std::ostringstream err;
    const int code = dispatch({"run", "--target", "hardware-baseline", "--source", source,
                               "--entry", "main.cpp", "--profile", "v1-baseline"},
                              out, err, default_handlers());

    // The host binary has no controller link: the run is expected to stop at the driver
    // stage, but only AFTER the generated code has been built for the target. A build
    // failure would surface as error[build] instead.
    CHECK(code == kExitFailure);
    CHECK_THAT(out.str(), ContainsSubstring("building 'main.cpp' for hardware-baseline"));
    CHECK_THAT(err.str(), ContainsSubstring("No baseline controller is reachable"));
    CHECK_THAT(err.str(), !ContainsSubstring("error[build]"));
}

TEST_CASE("committed generated fixture matches a fresh generation byte-for-byte",
          "[parity][generated-app]") {
    test::TempDir dir;
    const std::string out_dir = (dir.path() / "app").string();

    std::ostringstream out;
    std::ostringstream err;
    const int code =
        dispatch({"generate", "--image",
                  (std::filesystem::path(LEDART_FIXTURES_DIR) / "images" / "sample.png").string(),
                  "--out", out_dir, "--profile", "v1-baseline"},
                 out, err, default_handlers());
    REQUIRE(code == kExitOk);
    REQUIRE(err.str().empty());

    const std::filesystem::path fixture =
        std::filesystem::path(LEDART_EXAMPLES_DIR) / "generated-image";
    const std::map<std::string, std::string> committed = read_files(fixture);
    const std::map<std::string, std::string> fresh = read_files(out_dir);

    REQUIRE(committed.size() == 3);
    CHECK(fresh == committed);
}
