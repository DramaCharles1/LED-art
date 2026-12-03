#include "board_profile.hpp"
#include "diagnostics.hpp"
#include "profile_validator.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using namespace ledart;
using Catch::Matchers::ContainsSubstring;

TEST_CASE("v1-baseline profile id is accepted", "[profile-validator]") {
    CHECK(validate_profile_id("v1-baseline").valid());
    CHECK(resolve_profile("v1-baseline").has_value());
}

TEST_CASE("unknown profile id is rejected", "[profile-validator]") {
    const ProfileValidationResult result = validate_profile_id("v2");
    CHECK_FALSE(result.valid());
    REQUIRE(result.diagnostics.size() == 1);
    CHECK_THAT(result.diagnostics[0].message, ContainsSubstring("v1-baseline"));
    CHECK_FALSE(resolve_profile("v2").has_value());
}

TEST_CASE("board profile mismatches are rejected with field names", "[profile-validator]") {
    BoardProfile profile = baseline_board_profile();
    CHECK(validate_board_profile(profile).valid());

    profile.chain_length = 4;
    const ProfileValidationResult result = validate_board_profile(profile);
    CHECK_FALSE(result.valid());
    REQUIRE_FALSE(result.diagnostics.empty());
    CHECK_THAT(result.diagnostics[0].message, ContainsSubstring("chain_length"));
}

TEST_CASE("diagnostics format with phase and target", "[diagnostics]") {
    CHECK(format_diagnostic(make_error("build", "compile failed", "simulator")) ==
          "error[build] target=simulator: compile failed");
    CHECK(format_diagnostic(make_error("usage", "bad flag")) == "error[usage]: bad flag");

    const std::vector<Diagnostic> two{make_error("a", "x"), make_error("b", "y")};
    CHECK(format_diagnostics(two) == "error[a]: x\nerror[b]: y\n");
    CHECK(has_errors(two));
    CHECK_FALSE(has_errors({Diagnostic{Severity::Warning, "a", "", "w"}}));
}
