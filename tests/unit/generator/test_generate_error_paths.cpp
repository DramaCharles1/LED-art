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

// User Story 3 (specs/002-image-to-app/spec.md): every unusable input produces
// actionable feedback and no misleading artifacts. Each Error Contract case in
// specs/002-image-to-app/contracts/cli-generate-contract.md is covered: non-zero
// exit, contract-compliant stderr, and no project files written.

namespace {

std::string fixture_path(const char* name) {
    return (std::filesystem::path(LEDART_FIXTURES_DIR) / "images" / name).string();
}

struct Result {
    int exit_code{-1};
    std::string out;
    std::string err;
};

Result run_generate(const std::string& image, const std::string& out_dir,
                    const std::string& profile = "v1-baseline") {
    std::ostringstream out;
    std::ostringstream err;
    Result result;
    result.exit_code =
        dispatch({"generate", "--image", image, "--out", out_dir, "--profile", profile}, out, err,
                 default_handlers());
    result.out = out.str();
    result.err = err.str();
    return result;
}

void check_no_project_files(const std::filesystem::path& out_dir) {
    for (const char* name : {"main.cpp", "image_data.hpp", "README.md"}) {
        INFO(name);
        CHECK_FALSE(std::filesystem::exists(out_dir / name));
    }
}

} // namespace

TEST_CASE("missing image file reports the path and writes nothing", "[generator][error-paths]") {
    test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";
    const std::string image = fixture_path("does-not-exist.png");

    const Result result = run_generate(image, out_dir.string());
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("cannot read image file"));
    CHECK_THAT(result.err, ContainsSubstring(image));
    CHECK(result.out.empty());
    check_no_project_files(out_dir);
}

TEST_CASE("unsupported format lists the supported formats and writes nothing",
          "[generator][error-paths]") {
    test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";

    const Result result = run_generate(fixture_path("unsupported.dat"), out_dir.string());
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("unsupported image format"));
    CHECK_THAT(result.err, ContainsSubstring("PNG"));
    CHECK_THAT(result.err, ContainsSubstring("JPEG"));
    CHECK_THAT(result.err, ContainsSubstring("BMP"));
    CHECK(result.out.empty());
    check_no_project_files(out_dir);
}

TEST_CASE("animated input states v1 supports static images only and writes nothing",
          "[generator][error-paths]") {
    test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";

    const Result result = run_generate(fixture_path("animated.gif"), out_dir.string());
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("v1 supports static images only"));
    CHECK(result.out.empty());
    check_no_project_files(out_dir);
}

TEST_CASE("oversized dimensions include the offending size and the limit and write nothing",
          "[generator][error-paths]") {
    test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";

    const Result result = run_generate(fixture_path("oversized.png"), out_dir.string());
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("5000x1"));
    CHECK_THAT(result.err, ContainsSubstring("4096x4096"));
    CHECK(result.out.empty());
    check_no_project_files(out_dir);
}

TEST_CASE("unwritable output directory reports the path and reason and writes nothing",
          "[generator][error-paths]") {
    test::TempDir dir;
    // A regular file blocks the directory path, so creation must fail.
    dir.write("blocked");
    const std::filesystem::path out_dir = dir.path() / "blocked" / "nested";

    const Result result = run_generate(fixture_path("sample.png"), out_dir.string());
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("cannot create output directory"));
    CHECK_THAT(result.err, ContainsSubstring(out_dir.string()));
    CHECK(result.out.empty());
    for (const char* name : {"main.cpp", "image_data.hpp", "README.md"}) {
        INFO(name);
        CHECK_FALSE(std::filesystem::exists(dir.path() / "blocked" / name));
    }
    CHECK_FALSE(std::filesystem::exists(out_dir));
}

TEST_CASE("profile mismatch reuses the baseline validation message and writes nothing",
          "[generator][error-paths]") {
    test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";

    const Result result = run_generate(fixture_path("sample.png"), out_dir.string(), "v2");
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("error[validation]"));
    CHECK_THAT(result.err, ContainsSubstring("v1-baseline"));
    CHECK(result.out.empty());
    check_no_project_files(out_dir);
}

TEST_CASE("corrupt file reports a decode failure and writes nothing", "[generator][error-paths]") {
    test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";

    const Result result = run_generate(fixture_path("corrupt.png"), out_dir.string());
    CHECK(result.exit_code == kExitFailure);
    CHECK_THAT(result.err, ContainsSubstring("cannot decode image file"));
    CHECK_THAT(result.err, ContainsSubstring("corrupt.png"));
    CHECK(result.out.empty());
    check_no_project_files(out_dir);
}
