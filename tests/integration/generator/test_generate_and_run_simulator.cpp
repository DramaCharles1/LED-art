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

// User Story 1 (specs/002-image-to-app/spec.md): generating from a valid image
// produces a complete application project that compiles and runs unmodified in
// the simulator (acceptance scenarios 1-2).

#ifdef LEDART_HAS_SIMULATOR

TEST_CASE("generated app from sample.png runs in the simulator", "[generator][integration]") {
    test::use_headless_display();
    test::TempDir dir;
    const std::string out_dir = (dir.path() / "app").string();

    std::ostringstream generate_out;
    std::ostringstream generate_err;
    const std::vector<std::string> generate_args{
        "generate",
        "--image",
        (std::filesystem::path(LEDART_FIXTURES_DIR) / "images" / "sample.png").string(),
        "--out",
        out_dir,
        "--profile",
        "v1-baseline"};
    const int generate_code =
        dispatch(generate_args, generate_out, generate_err, default_handlers());

    REQUIRE(generate_code == kExitOk);
    REQUIRE(generate_err.str().empty());
    REQUIRE(std::filesystem::exists(std::filesystem::path(out_dir) / "main.cpp"));
    REQUIRE(std::filesystem::exists(std::filesystem::path(out_dir) / "image_data.hpp"));
    REQUIRE(std::filesystem::exists(std::filesystem::path(out_dir) / "README.md"));

    // Run the unmodified generated project through the public simulator pipeline
    // (spec US1 acceptance scenario 2; SDL renders headless via the dummy driver).
    std::ostringstream run_out;
    std::ostringstream run_err;
    const int run_code = dispatch({"run", "--target", "simulator", "--source", out_dir, "--entry",
                                   "main.cpp", "--profile", "v1-baseline", "--frames", "5"},
                                  run_out, run_err, default_handlers());

    CHECK(run_code == kExitOk);
    CHECK(run_err.str().empty());
    CHECK_THAT(run_out.str(), ContainsSubstring("completed after 5 frames on simulator"));
}

#endif
