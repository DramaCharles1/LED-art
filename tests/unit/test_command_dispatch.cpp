#include "command_dispatch.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <sstream>

using namespace ledart;
using namespace ledart::cli;
using Catch::Matchers::ContainsSubstring;

namespace {

struct Captured {
    int exit_code{-1};
    std::string out;
    std::string err;
    int run_calls{0};
    int signoff_calls{0};
    RunOptions run;
    ParitySignoffOptions signoff;
};

Captured invoke(const std::vector<std::string>& args) {
    Captured captured;
    CommandHandlers handlers = default_handlers();
    handlers.run = [&](const RunOptions& options, std::ostream&, std::ostream&) {
        ++captured.run_calls;
        captured.run = options;
        return kExitOk;
    };
    handlers.parity_signoff = [&](const ParitySignoffOptions& options, std::ostream&,
                                  std::ostream&) {
        ++captured.signoff_calls;
        captured.signoff = options;
        return kExitOk;
    };
    std::ostringstream out;
    std::ostringstream err;
    captured.exit_code = dispatch(args, out, err, handlers);
    captured.out = out.str();
    captured.err = err.str();
    return captured;
}

} // namespace

TEST_CASE("no command and unknown command are usage errors", "[cli]") {
    CHECK(invoke({}).exit_code == kExitUsage);

    const Captured unknown = invoke({"frobnicate"});
    CHECK(unknown.exit_code == kExitUsage);
    CHECK_THAT(unknown.err, ContainsSubstring("Unknown command 'frobnicate'"));
}

TEST_CASE("help prints usage to stdout", "[cli]") {
    const Captured result = invoke({"--help"});
    CHECK(result.exit_code == kExitOk);
    CHECK_THAT(result.out, ContainsSubstring("ledart run"));
    CHECK(result.err.empty());
}

TEST_CASE("validate-profile accepts the baseline and rejects others", "[cli]") {
    const Captured ok = invoke({"validate-profile", "--profile", "v1-baseline"});
    CHECK(ok.exit_code == kExitOk);
    CHECK_THAT(ok.out, ContainsSubstring("v1-baseline"));

    const Captured bad = invoke({"validate-profile", "--profile", "other"});
    CHECK(bad.exit_code == kExitFailure);
    CHECK_THAT(bad.err, ContainsSubstring("error[validation]"));
}

TEST_CASE("validate-profile requires --profile", "[cli]") {
    const Captured result = invoke({"validate-profile"});
    CHECK(result.exit_code == kExitUsage);
    CHECK_THAT(result.err, ContainsSubstring("--profile"));
}

TEST_CASE("run passes validated options to the handler", "[cli]") {
    test::TempDir dir;
    dir.write("main.cpp");

    const Captured result = invoke({"run", "--target", "simulator", "--source", dir.path().string(),
                                    "--entry", "main.cpp", "--profile", "v1-baseline"});
    CHECK(result.exit_code == kExitOk);
    REQUIRE(result.run_calls == 1);
    CHECK(result.run.target == BuildTarget::Simulator);
    CHECK(result.run.entry == "main.cpp");
    CHECK(result.run.profile == "v1-baseline");
}

TEST_CASE("run accepts the hardware-baseline target", "[cli]") {
    test::TempDir dir;
    dir.write("main.cpp");

    const Captured result =
        invoke({"run", "--target", "hardware-baseline", "--source", dir.path().string(), "--entry",
                "main.cpp", "--profile", "v1-baseline"});
    CHECK(result.exit_code == kExitOk);
    CHECK(result.run.target == BuildTarget::HardwareBaseline);
}

TEST_CASE("run rejects invalid input before calling the handler", "[cli]") {
    test::TempDir dir;
    dir.write("main.cpp");
    const std::string source = dir.path().string();

    SECTION("unknown target") {
        const Captured result = invoke({"run", "--target", "gpu", "--source", source, "--entry",
                                        "main.cpp", "--profile", "v1-baseline"});
        CHECK(result.exit_code == kExitUsage);
        CHECK(result.run_calls == 0);
    }
    SECTION("non-baseline profile") {
        const Captured result = invoke({"run", "--target", "simulator", "--source", source,
                                        "--entry", "main.cpp", "--profile", "v2"});
        CHECK(result.exit_code == kExitFailure);
        CHECK(result.run_calls == 0);
        CHECK_THAT(result.err, ContainsSubstring("target=simulator"));
    }
    SECTION("entry outside source") {
        const Captured result = invoke({"run", "--target", "simulator", "--source", source,
                                        "--entry", "../main.cpp", "--profile", "v1-baseline"});
        CHECK(result.exit_code == kExitFailure);
        CHECK(result.run_calls == 0);
        CHECK_THAT(result.err, ContainsSubstring("entry_file MUST exist under source_root."));
    }
    SECTION("missing source directory") {
        const Captured result =
            invoke({"run", "--target", "simulator", "--source", source + "/nope", "--entry",
                    "main.cpp", "--profile", "v1-baseline"});
        CHECK(result.exit_code == kExitFailure);
        CHECK(result.run_calls == 0);
    }
    SECTION("missing option") {
        const Captured result = invoke({"run", "--target", "simulator", "--source", source});
        CHECK(result.exit_code == kExitUsage);
        CHECK_THAT(result.err, ContainsSubstring("Missing required option"));
    }
    SECTION("unknown option") {
        const Captured result = invoke({"run", "--bogus", "x"});
        CHECK(result.exit_code == kExitUsage);
        CHECK_THAT(result.err, ContainsSubstring("Unknown argument '--bogus'"));
    }
    SECTION("option without value") {
        const Captured result = invoke({"run", "--target"});
        CHECK(result.exit_code == kExitUsage);
    }
    SECTION("duplicate option") {
        const Captured result = invoke({"run", "--target", "simulator", "--target", "simulator"});
        CHECK(result.exit_code == kExitUsage);
        CHECK_THAT(result.err, ContainsSubstring("more than once"));
    }
}

TEST_CASE("default run handler routes hardware-baseline to the hardware command", "[cli]") {
    test::TempDir dir;
    dir.write("main.cpp", test::kCounterApp);

    std::ostringstream out;
    std::ostringstream err;
    const int code =
        dispatch({"run", "--target", "hardware-baseline", "--source", dir.path().string(),
                  "--entry", "main.cpp", "--profile", "v1-baseline", "--frames", "2"},
                 out, err, default_handlers());
    CHECK(code == kExitFailure);
    CHECK_THAT(err.str(), ContainsSubstring("target=hardware-baseline"));
    CHECK_THAT(err.str(), !ContainsSubstring("not implemented"));
}

TEST_CASE("parity signoff parses options", "[cli]") {
    const Captured result =
        invoke({"parity", "signoff", "--scenario", "s1", "--sim-run", "sim-1", "--hw-run", "hw-1",
                "--result", "accepted", "--notes", "looks right"});
    CHECK(result.exit_code == kExitOk);
    REQUIRE(result.signoff_calls == 1);
    CHECK(result.signoff.scenario == "s1");
    CHECK(result.signoff.sim_run == "sim-1");
    CHECK(result.signoff.hw_run == "hw-1");
    CHECK(result.signoff.result == SignoffStatus::Accepted);
    CHECK(result.signoff.notes == "looks right");
}

TEST_CASE("parity signoff notes are optional and result is validated", "[cli]") {
    const Captured no_notes = invoke({"parity", "signoff", "--scenario", "s1", "--sim-run", "a",
                                      "--hw-run", "b", "--result", "rejected"});
    CHECK(no_notes.exit_code == kExitOk);
    CHECK(no_notes.signoff.result == SignoffStatus::Rejected);
    CHECK(no_notes.signoff.notes.empty());

    const Captured bad = invoke({"parity", "signoff", "--scenario", "s1", "--sim-run", "a",
                                 "--hw-run", "b", "--result", "maybe"});
    CHECK(bad.exit_code == kExitUsage);
    CHECK(bad.signoff_calls == 0);

    CHECK(invoke({"parity"}).exit_code == kExitUsage);
    CHECK(invoke({"parity", "other"}).exit_code == kExitUsage);
}
