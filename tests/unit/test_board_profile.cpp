#include "board_profile.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using Catch::Matchers::ContainsSubstring;
using ledart::baseline_board_profile;
using ledart::BoardProfile;

TEST_CASE("baseline profile references match the profile contract", "[board-profile]") {
    const BoardProfile& baseline = baseline_board_profile();
    CHECK(baseline.profile_id == "v1-baseline");
    CHECK(baseline.controller_model_ref == "1005012196737264");
    CHECK(baseline.panel_model_ref == "1005004933061424");
}

TEST_CASE("baseline profile is valid", "[board-profile]") {
    CHECK(baseline_board_profile().validate().empty());
}

TEST_CASE("mismatching fields are named in the rejection", "[board-profile]") {
    BoardProfile profile = baseline_board_profile();

    SECTION("width_px") {
        profile.width_px += 1;
        const auto diagnostics = profile.validate();
        REQUIRE(diagnostics.size() == 2);
        CHECK_THAT(diagnostics[0].message,
                   ContainsSubstring("Values MUST match baseline panel/controller profile in v1."));
        CHECK_THAT(diagnostics[0].message, ContainsSubstring("width_px"));
    }
    SECTION("height_px") {
        profile.height_px += 1;
        CHECK_THAT(profile.validate()[0].message, ContainsSubstring("height_px"));
    }
    SECTION("chain_length") {
        profile.chain_length += 1;
        CHECK_THAT(profile.validate()[0].message, ContainsSubstring("chain_length"));
    }
    SECTION("scan_mode") {
        profile.scan_mode = "1/8";
        CHECK_THAT(profile.validate()[0].message, ContainsSubstring("scan_mode"));
    }
    SECTION("panel_model_ref") {
        profile.panel_model_ref = "other";
        CHECK_THAT(profile.validate()[0].message, ContainsSubstring("panel_model_ref"));
    }
    SECTION("controller_model_ref") {
        profile.controller_model_ref = "other";
        CHECK_THAT(profile.validate()[0].message, ContainsSubstring("controller_model_ref"));
    }
    SECTION("profile_id") {
        profile.profile_id = "v2";
        CHECK_THAT(profile.validate()[0].message, ContainsSubstring("profile_id"));
    }
}

TEST_CASE("a non-matching profile is rejected with the verbatim rule", "[board-profile]") {
    BoardProfile profile = baseline_board_profile();
    profile.width_px = 128;
    profile.height_px = 64;

    const auto diagnostics = profile.validate();
    REQUIRE(diagnostics.size() == 3); // two field mismatches plus the rejection
    CHECK_THAT(diagnostics.back().message,
               ContainsSubstring("Any non-matching dimension/configuration MUST be rejected."));
}
