#include "parity_result.hpp"
#include "reference_scenarios.hpp"

#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>

using namespace ledart;

namespace {

std::string read_file(const std::filesystem::path& path) {
    std::ifstream in(path);
    REQUIRE(in.good());
    std::stringstream content;
    content << in.rdbuf();
    return content.str();
}

} // namespace

TEST_CASE("reference scenario ids are unique and well formed", "[parity][scenarios]") {
    REQUIRE_FALSE(reference_scenarios().empty());

    const std::regex id_format("scenario-[0-9]{2}");
    std::set<std::string> seen;
    for (const ReferenceScenario& scenario : reference_scenarios()) {
        CAPTURE(scenario.id);
        CHECK(std::regex_match(scenario.id, id_format));
        CHECK(seen.insert(scenario.id).second);
        CHECK_FALSE(scenario.title.empty());
        CHECK(find_reference_scenario(scenario.id) == &scenario);
    }
    CHECK(reference_scenario_ids().size() == reference_scenarios().size());
    CHECK(find_reference_scenario("scenario-00") == nullptr);
    CHECK(find_reference_scenario("") == nullptr);
}

TEST_CASE("every reference scenario names a required example application", "[parity][scenarios]") {
    const std::filesystem::path examples = LEDART_EXAMPLES_DIR;
    std::set<std::string> used;
    for (const ReferenceScenario& scenario : reference_scenarios()) {
        CAPTURE(scenario.id, scenario.example);
        CHECK(std::filesystem::exists(examples / scenario.example / "main.cpp"));
        used.insert(scenario.example);
    }
    // Both required examples take part in parity review.
    CHECK(used.count("example1") == 1);
    CHECK(used.count("example2") == 1);
}

TEST_CASE("the scenario catalog document lists every scenario and its sign-off rule",
          "[parity][scenarios]") {
    const std::filesystem::path docs = LEDART_DOCS_DIR;
    const std::string catalog = read_file(docs / "hardware" / "parity-reference-scenarios.md");

    for (const ReferenceScenario& scenario : reference_scenarios()) {
        CAPTURE(scenario.id);
        CHECK(catalog.find("`" + scenario.id + "`") != std::string::npos);
        CHECK(catalog.find("apps/examples/" + scenario.example) != std::string::npos);
    }

    // No documented scenario may be missing from the code catalog.
    const std::regex documented("`(scenario-[0-9]{2})`");
    for (std::sregex_iterator it(catalog.begin(), catalog.end(), documented), end; it != end;
         ++it) {
        CAPTURE((*it)[1].str());
        CHECK(find_reference_scenario((*it)[1].str()) != nullptr);
    }

    CHECK(catalog.find("explicit sign-off") != std::string::npos);
    CHECK(catalog.find("accepted") != std::string::npos);
    CHECK(catalog.find("rejected") != std::string::npos);
}

TEST_CASE("the parity checklist document covers sign-off for every scenario",
          "[parity][scenarios]") {
    const std::filesystem::path docs = LEDART_DOCS_DIR;
    const std::string checklist = read_file(docs / "hardware" / "parity-checklist.md");

    CHECK(checklist.find("ledart parity signoff") != std::string::npos);
    CHECK(checklist.find("accepted") != std::string::npos);
    CHECK(checklist.find("rejected") != std::string::npos);
    CHECK(checklist.find("Every reference scenario needs one.") != std::string::npos);
}

TEST_CASE("a draft result without a sign-off status fails validation", "[parity][scenarios]") {
    ParityResult draft;
    draft.parity_id = "parity-001";
    draft.scenario_id = "scenario-01";
    draft.sim_run_id = "run-sim-01";
    draft.hw_run_id = "run-hw-01";
    draft.signed_by = "operator";
    CHECK_FALSE(draft.validate().empty());

    draft.signoff_status = SignoffStatus::Accepted;
    CHECK(draft.validate().empty());
    draft.signoff_status = SignoffStatus::Rejected;
    CHECK(draft.validate().empty());
}
