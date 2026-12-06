#include "command_dispatch.hpp"
#include "parity_signoff_command.hpp"
#include "parity_store.hpp"
#include "reference_scenarios.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

struct Outcome {
    int exit_code{-1};
    std::string out;
    std::string err;
};

ParitySignoffOptions signoff(const std::string& scenario, SignoffStatus result,
                             const std::string& notes = "") {
    ParitySignoffOptions options;
    options.scenario = scenario;
    options.sim_run = "run-sim-01";
    options.hw_run = "run-hw-01";
    options.result = result;
    options.notes = notes;
    return options;
}

Outcome record(const ParityStore& store, const ParitySignoffOptions& options) {
    std::ostringstream out;
    std::ostringstream err;
    Outcome outcome;
    outcome.exit_code = parity_signoff_command(options, store, out, err);
    outcome.out = out.str();
    outcome.err = err.str();
    return outcome;
}

std::vector<ParityResult> load_all(const ParityStore& store) {
    std::vector<ParityResult> results;
    std::vector<Diagnostic> diagnostics;
    REQUIRE(store.load(results, diagnostics));
    REQUIRE(diagnostics.empty());
    return results;
}

std::string store_path(const test::TempDir& dir) {
    return (dir.path() / "parity-results.tsv").string();
}

} // namespace

TEST_CASE("an accepted sign-off is recorded and can be read back", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));

    const Outcome outcome =
        record(store, signoff("scenario-01", SignoffStatus::Accepted, "single-user verification"));
    CHECK(outcome.exit_code == kExitOk);
    CHECK_THAT(outcome.out, ContainsSubstring("scenario-01 accepted"));
    CHECK_THAT(outcome.out, ContainsSubstring("run-sim-01"));
    CHECK_THAT(outcome.out, ContainsSubstring("run-hw-01"));
    CHECK(outcome.err.empty());

    const std::vector<ParityResult> results = load_all(store);
    REQUIRE(results.size() == 1);
    CHECK(results[0].parity_id == "parity-001");
    CHECK(results[0].scenario_id == "scenario-01");
    CHECK(results[0].sim_run_id == "run-sim-01");
    CHECK(results[0].hw_run_id == "run-hw-01");
    CHECK(results[0].signoff_status == SignoffStatus::Accepted);
    CHECK_FALSE(results[0].signed_by.empty());
    CHECK(results[0].notes == "single-user verification");
    CHECK(results[0].validate().empty());
}

TEST_CASE("a rejected sign-off is recorded as an explicit outcome", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));

    const Outcome outcome =
        record(store, signoff("scenario-02", SignoffStatus::Rejected, "trail color differs"));
    CHECK(outcome.exit_code == kExitOk);
    CHECK_THAT(outcome.out, ContainsSubstring("scenario-02 rejected"));

    const std::vector<ParityResult> results = load_all(store);
    REQUIRE(results.size() == 1);
    CHECK(results[0].signoff_status == SignoffStatus::Rejected);
    CHECK(results[0].notes == "trail color differs");
}

TEST_CASE("sign-offs accumulate with sequential ids", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));

    REQUIRE(record(store, signoff("scenario-01", SignoffStatus::Rejected)).exit_code == kExitOk);
    REQUIRE(record(store, signoff("scenario-01", SignoffStatus::Accepted)).exit_code == kExitOk);

    const std::vector<ParityResult> results = load_all(store);
    REQUIRE(results.size() == 2);
    CHECK(results[0].parity_id == "parity-001");
    CHECK(results[1].parity_id == "parity-002");
    CHECK(results[0].signoff_status == SignoffStatus::Rejected);
    CHECK(results[1].signoff_status == SignoffStatus::Accepted);
}

TEST_CASE("sign-off reports which reference scenarios still lack one", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));

    const Outcome first = record(store, signoff("scenario-01", SignoffStatus::Accepted));
    CHECK_THAT(first.out, ContainsSubstring("still without a sign-off: scenario-02, scenario-03."));

    const Outcome second = record(store, signoff("scenario-02", SignoffStatus::Rejected));
    CHECK_THAT(second.out, ContainsSubstring("still without a sign-off: scenario-03."));

    const Outcome third = record(store, signoff("scenario-03", SignoffStatus::Accepted));
    CHECK_THAT(third.out, ContainsSubstring("Every reference scenario has a sign-off."));

    // Rejected or accepted, an explicit status satisfies the coverage rule.
    CHECK(validate_signoff_coverage(reference_scenario_ids(), load_all(store)).empty());
}

TEST_CASE("coverage fails until every reference scenario is signed off", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));
    CHECK(load_all(store).empty());
    CHECK(validate_signoff_coverage(reference_scenario_ids(), {}).size() ==
          reference_scenario_ids().size());

    record(store, signoff("scenario-01", SignoffStatus::Accepted));
    const std::vector<Diagnostic> missing =
        validate_signoff_coverage(reference_scenario_ids(), load_all(store));
    REQUIRE(missing.size() == 2);
    CHECK_THAT(missing[0].message, ContainsSubstring("scenario-02"));
    CHECK_THAT(missing[1].message, ContainsSubstring("scenario-03"));
}

TEST_CASE("an unknown scenario is rejected and nothing is stored", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));

    const Outcome outcome = record(store, signoff("scenario-99", SignoffStatus::Accepted));
    CHECK(outcome.exit_code == kExitFailure);
    CHECK_THAT(outcome.err, ContainsSubstring("Unknown reference scenario 'scenario-99'"));
    CHECK_THAT(outcome.err, ContainsSubstring("scenario-01"));
    CHECK(outcome.out.empty());
    CHECK_FALSE(std::filesystem::exists(store.path()));
}

TEST_CASE("an incomplete sign-off is rejected and nothing is stored", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));

    ParitySignoffOptions options = signoff("scenario-01", SignoffStatus::Accepted);
    options.hw_run.clear();
    const Outcome outcome = record(store, options);
    CHECK(outcome.exit_code == kExitFailure);
    CHECK_THAT(outcome.err, ContainsSubstring("hw_run_id MUST be set."));
    CHECK_FALSE(std::filesystem::exists(store.path()));
}

TEST_CASE("notes with tabs, newlines, and backslashes survive storage", "[parity][signoff]") {
    test::TempDir dir;
    const ParityStore store(store_path(dir));
    const std::string notes = "line one\nline\ttwo\\three\r";

    REQUIRE(record(store, signoff("scenario-01", SignoffStatus::Accepted, notes)).exit_code ==
            kExitOk);
    REQUIRE(record(store, signoff("scenario-02", SignoffStatus::Accepted)).exit_code == kExitOk);

    const std::vector<ParityResult> results = load_all(store);
    REQUIRE(results.size() == 2);
    CHECK(results[0].notes == notes);
    CHECK(results[1].notes.empty());
}

TEST_CASE("a malformed store is reported and left untouched", "[parity][signoff]") {
    test::TempDir dir;
    dir.write("parity-results.tsv", "not a record\n");
    const ParityStore store(store_path(dir));

    const Outcome outcome = record(store, signoff("scenario-01", SignoffStatus::Accepted));
    CHECK(outcome.exit_code == kExitFailure);
    CHECK_THAT(outcome.err, ContainsSubstring("line 1 is not a valid sign-off record"));

    std::ifstream in(store.path());
    std::stringstream content;
    content << in.rdbuf();
    CHECK(content.str() == "not a record\n");
}

TEST_CASE("the parity signoff command uses LEDART_PARITY_STORE", "[parity][signoff][cli]") {
    test::TempDir dir;
    const std::string path = (dir.path() / "nested" / "results.tsv").string();
    setenv("LEDART_PARITY_STORE", path.c_str(), 1);
    CHECK(default_parity_store_path() == path);

    std::ostringstream out;
    std::ostringstream err;
    const int code = dispatch({"parity", "signoff", "--scenario", "scenario-01", "--sim-run",
                               "run-sim-01", "--hw-run", "run-hw-01", "--result", "accepted"},
                              out, err, default_handlers());
    unsetenv("LEDART_PARITY_STORE");

    CHECK(code == kExitOk);
    CHECK(err.str().empty());
    CHECK(load_all(ParityStore(path)).size() == 1);
}
