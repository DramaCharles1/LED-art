#include "parity_result.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using namespace ledart;
using Catch::Matchers::ContainsSubstring;

namespace {

ParityResult complete_result(const std::string& scenario) {
    ParityResult result;
    result.parity_id = "p-" + scenario;
    result.scenario_id = scenario;
    result.sim_run_id = "sim-1";
    result.hw_run_id = "hw-1";
    result.signoff_status = SignoffStatus::Accepted;
    result.signed_by = "operator";
    return result;
}

} // namespace

TEST_CASE("signed-off parity result is valid", "[parity-result]") {
    ParityResult result = complete_result("s1");
    CHECK(result.validate().empty());

    result.signoff_status = SignoffStatus::Rejected;
    CHECK(result.validate().empty());
}

TEST_CASE("parity result without sign-off status is invalid", "[parity-result]") {
    ParityResult result = complete_result("s1");
    result.signoff_status.reset();

    const auto diagnostics = result.validate();
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(diagnostics[0].message,
               ContainsSubstring("Each reference scenario MUST have an explicit sign-off status."));
}

TEST_CASE("self sign-off by the single operator is allowed", "[parity-result]") {
    ParityResult result = complete_result("s1");
    result.signed_by = "operator";
    result.notes = "self-verified";
    CHECK(result.validate().empty());
}

TEST_CASE("required identifiers must be set", "[parity-result]") {
    ParityResult result = complete_result("s1");
    result.hw_run_id.clear();
    result.sim_run_id.clear();
    CHECK(result.validate().size() == 2);
}

TEST_CASE("every reference scenario needs a sign-off", "[parity-result]") {
    const std::vector<std::string> scenarios{"s1", "s2"};

    SECTION("all covered") {
        CHECK(validate_signoff_coverage(scenarios, {complete_result("s1"), complete_result("s2")})
                  .empty());
    }
    SECTION("missing scenario") {
        const auto diagnostics = validate_signoff_coverage(scenarios, {complete_result("s1")});
        REQUIRE(diagnostics.size() == 1);
        CHECK_THAT(diagnostics[0].message, ContainsSubstring("s2"));
    }
    SECTION("draft result does not count") {
        ParityResult draft = complete_result("s2");
        draft.signoff_status.reset();
        CHECK(validate_signoff_coverage(scenarios, {complete_result("s1"), draft}).size() == 1);
    }
}

TEST_CASE("sign-off status parses and prints", "[parity-result]") {
    CHECK(parse_signoff_status("accepted") == SignoffStatus::Accepted);
    CHECK(parse_signoff_status("rejected") == SignoffStatus::Rejected);
    CHECK_FALSE(parse_signoff_status("maybe").has_value());
    CHECK(std::string(to_string(SignoffStatus::Accepted)) == "accepted");
}
