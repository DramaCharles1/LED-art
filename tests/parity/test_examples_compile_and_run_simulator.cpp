#include "command_dispatch.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <filesystem>
#include <sstream>
#include <string>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

// Done-gate: both required example applications compile and run in the simulator through the
// public `ledart run` command.

#ifdef LEDART_HAS_SIMULATOR

TEST_CASE("required examples compile and run in the simulator", "[parity][examples]") {
    test::use_headless_display();
    const std::string example = GENERATE(as<std::string>{}, "example1", "example2");
    CAPTURE(example);
    const std::string source = std::string(LEDART_EXAMPLES_DIR) + "/" + example;

    std::ostringstream out;
    std::ostringstream err;
    const int code = dispatch({"run", "--target", "simulator", "--source", source, "--entry",
                               "main.cpp", "--profile", "v1-baseline", "--frames", "10"},
                              out, err, default_handlers());

    CHECK(code == kExitOk);
    CHECK_THAT(out.str(), ContainsSubstring("completed after 10 frames on simulator"));
    CHECK(err.str().empty());
}

#endif

TEST_CASE("required examples ship usage notes", "[parity][examples]") {
    for (const char* example : {"example1", "example2"}) {
        CAPTURE(example);
        const std::filesystem::path dir = std::filesystem::path(LEDART_EXAMPLES_DIR) / example;
        CHECK(std::filesystem::exists(dir / "main.cpp"));
        CHECK(std::filesystem::exists(dir / "README.md"));
    }
}
