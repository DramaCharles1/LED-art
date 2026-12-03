#include "application_source_package.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

using Catch::Matchers::ContainsSubstring;
using ledart::ApplicationSourcePackage;
using ledart::BuildTarget;
using ledart::test::TempDir;

TEST_CASE("source package with an entry file under the root is valid", "[source-package]") {
    TempDir dir;
    dir.write("src/main.cpp", "int main() {}");

    ApplicationSourcePackage package;
    package.source_root = dir.path().string();
    package.entry_file = "src/main.cpp";
    package.build_profile = BuildTarget::Simulator;

    CHECK(package.validate().empty());

    package.build_profile = BuildTarget::HardwareBaseline;
    CHECK(package.validate().empty());
}

TEST_CASE("missing entry file is rejected with the verbatim rule", "[source-package]") {
    TempDir dir;

    ApplicationSourcePackage package;
    package.source_root = dir.path().string();
    package.entry_file = "main.cpp";

    const auto diagnostics = package.validate();
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(diagnostics[0].message,
               ContainsSubstring("entry_file MUST exist under source_root."));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("main.cpp"));
}

TEST_CASE("entry file must not escape the source root", "[source-package]") {
    TempDir dir;
    dir.write("outside.cpp");
    dir.write("root/inside.cpp");

    ApplicationSourcePackage package;
    package.source_root = (dir.path() / "root").string();

    SECTION("parent traversal") {
        package.entry_file = "../outside.cpp";
        CHECK(package.validate().size() == 1);
    }
    SECTION("absolute path") {
        package.entry_file = (dir.path() / "outside.cpp").string();
        CHECK(package.validate().size() == 1);
    }
    SECTION("symlink pointing outside the root") {
        std::error_code ec;
        std::filesystem::create_symlink(dir.path() / "outside.cpp",
                                        dir.path() / "root" / "link.cpp", ec);
        if (ec) {
            SKIP("symlinks are not supported here");
        }
        package.entry_file = "link.cpp";
        CHECK(package.validate().size() == 1);
    }
    SECTION("entry inside the root is accepted") {
        package.entry_file = "inside.cpp";
        CHECK(package.validate().empty());
    }
}

TEST_CASE("entry file that is a directory or empty is rejected", "[source-package]") {
    TempDir dir;
    dir.write("sub/main.cpp");

    ApplicationSourcePackage package;
    package.source_root = dir.path().string();

    package.entry_file = "sub";
    CHECK(package.validate().size() == 1);

    package.entry_file = "";
    CHECK(package.validate().size() == 1);
}

TEST_CASE("unsupported build profile is rejected", "[source-package]") {
    TempDir dir;
    dir.write("main.cpp");

    ApplicationSourcePackage package;
    package.source_root = dir.path().string();
    package.entry_file = "main.cpp";
    package.build_profile = static_cast<BuildTarget>(99);

    const auto diagnostics = package.validate();
    REQUIRE(diagnostics.size() == 1);
    CHECK_THAT(diagnostics[0].message,
               ContainsSubstring("build_profile MUST be one of supported v1 target values."));
}
