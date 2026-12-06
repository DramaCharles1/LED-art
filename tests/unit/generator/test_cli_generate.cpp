#include "command_dispatch.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

std::string fixture_path(const char* name) {
    return (std::filesystem::path(LEDART_FIXTURES_DIR) / "images" / name).string();
}

struct Result {
    int exit_code{-1};
    std::string out;
    std::string err;
};

Result invoke(const std::vector<std::string>& args) {
    std::ostringstream out;
    std::ostringstream err;
    Result result;
    result.exit_code = dispatch(args, out, err, default_handlers());
    result.out = out.str();
    result.err = err.str();
    return result;
}

} // namespace

TEST_CASE("generate succeeds and prints the summary for a valid image", "[generator][cli]") {
    test::TempDir dir;
    const std::string out_dir = (dir.path() / "app").string();

    const Result result = invoke({"generate", "--image", fixture_path("sample.png"), "--out",
                                  out_dir, "--profile", "v1-baseline"});

    CHECK(result.exit_code == kExitOk);
    CHECK(result.err.empty());
    // Detected format, original dimensions, fitted placement, and files written
    // (contracts/cli-generate-contract.md "Output Contract").
    CHECK_THAT(result.out, ContainsSubstring("format: png"));
    CHECK_THAT(result.out, ContainsSubstring("original dimensions: 8 x 4"));
    CHECK_THAT(result.out, ContainsSubstring("fitted placement: 64 x 32 at 0,0"));
    CHECK_THAT(result.out, ContainsSubstring("main.cpp"));
    CHECK_THAT(result.out, ContainsSubstring("image_data.hpp"));
    CHECK_THAT(result.out, ContainsSubstring("README.md"));

    CHECK(std::filesystem::exists(std::filesystem::path(out_dir) / "main.cpp"));
    CHECK(std::filesystem::exists(std::filesystem::path(out_dir) / "image_data.hpp"));
    CHECK(std::filesystem::exists(std::filesystem::path(out_dir) / "README.md"));
}

TEST_CASE("generate defaults the profile to v1-baseline", "[generator][cli]") {
    test::TempDir dir;
    const Result result =
        invoke({"generate", "--image", fixture_path("sample.png"), "--out", dir.path().string()});
    CHECK(result.exit_code == kExitOk);
    CHECK_THAT(result.out, ContainsSubstring("v1-baseline"));
}

TEST_CASE("generate rejects an unknown flag as a usage error", "[generator][cli]") {
    test::TempDir dir;
    const Result result = invoke({"generate", "--image", fixture_path("sample.png"), "--out",
                                  dir.path().string(), "--bogus", "x"});
    CHECK(result.exit_code == kExitUsage);
    CHECK_THAT(result.err, ContainsSubstring("Unknown argument '--bogus'"));
    CHECK(result.out.empty());
    CHECK_FALSE(std::filesystem::exists(dir.path() / "main.cpp"));
}

TEST_CASE("generate requires --image and --out", "[generator][cli]") {
    CHECK(invoke({"generate"}).exit_code == kExitUsage);
    CHECK(invoke({"generate", "--image", fixture_path("sample.png")}).exit_code == kExitUsage);
}

TEST_CASE("generate rejects a non-baseline profile", "[generator][cli]") {
    test::TempDir dir;
    const Result result = invoke({"generate", "--image", fixture_path("sample.png"), "--out",
                                  dir.path().string(), "--profile", "v2"});
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("error[validation]"));
    CHECK_THAT(result.err, ContainsSubstring("v1-baseline"));
    CHECK(result.out.empty());
    CHECK_FALSE(std::filesystem::exists(dir.path() / "main.cpp"));
}

TEST_CASE("generate failure reports the loader diagnostic and writes no files",
          "[generator][cli]") {
    test::TempDir dir;
    const std::string out_dir = (dir.path() / "app").string();

    const Result result =
        invoke({"generate", "--image", fixture_path("corrupt.png"), "--out", out_dir});
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("error[generate]"));
    CHECK_THAT(result.err, ContainsSubstring("cannot decode"));
    CHECK(result.out.empty());
    CHECK_FALSE(std::filesystem::exists(std::filesystem::path(out_dir) / "main.cpp"));
    CHECK_FALSE(std::filesystem::exists(std::filesystem::path(out_dir) / "image_data.hpp"));
    CHECK_FALSE(std::filesystem::exists(std::filesystem::path(out_dir) / "README.md"));
}
