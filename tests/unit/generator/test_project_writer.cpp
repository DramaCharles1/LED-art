#include "fit_transform.hpp"
#include "image_loader.hpp"
#include "project_writer.hpp"
#include "test_support.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

using Catch::Matchers::ContainsSubstring;
using ledart::generator::FittedMeta;
using ledart::generator::ImageFormat;
using ledart::generator::SourceMeta;
using ledart::generator::write_project;

namespace {

// Deterministic 64x32 RGB pattern; the value depends on the position only.
std::vector<std::uint8_t> pattern_pixels() {
    std::vector<std::uint8_t> pixels(64 * 32 * 3);
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        pixels[i] = static_cast<std::uint8_t>((i * 7 + 3) % 256);
    }
    return pixels;
}

const SourceMeta kSourceMeta{ImageFormat::Png, 8, 4};
const FittedMeta kFittedMeta{64, 32, 0, 0};

std::map<std::string, std::string> read_files(const std::filesystem::path& dir) {
    std::map<std::string, std::string> contents;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        std::ifstream file(entry.path(), std::ios::binary);
        contents[entry.path().filename().string()] =
            std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }
    return contents;
}

// Extracts the pixel literals from a generated image_data.hpp (the values
// between the braces of the kImagePixels initializer).
std::vector<std::uint8_t> extract_pixels(const std::string& image_data_hpp) {
    const std::size_t start = image_data_hpp.find("kImagePixels[");
    REQUIRE(start != std::string::npos);
    const std::size_t brace = image_data_hpp.find('{', start);
    REQUIRE(brace != std::string::npos);

    std::vector<std::uint8_t> pixels;
    bool closed = false;
    std::size_t pos = brace + 1;
    while (pos < image_data_hpp.size()) {
        const char c = image_data_hpp[pos];
        if (c == '}') {
            closed = true;
            break;
        }
        if (c >= '0' && c <= '9') {
            int value = 0;
            while (pos < image_data_hpp.size() && image_data_hpp[pos] >= '0' &&
                   image_data_hpp[pos] <= '9') {
                value = value * 10 + (image_data_hpp[pos] - '0');
                ++pos;
            }
            pixels.push_back(static_cast<std::uint8_t>(value));
        } else {
            ++pos;
        }
    }
    REQUIRE(closed);
    return pixels;
}

} // namespace

TEST_CASE("writer emits exactly the three contract files", "[generator][project-writer]") {
    ledart::test::TempDir dir;
    const auto diagnostics =
        write_project(dir.path() / "app", kSourceMeta, kFittedMeta, pattern_pixels());
    REQUIRE(diagnostics.empty());

    const std::map<std::string, std::string> files = read_files(dir.path() / "app");
    REQUIRE(files.size() == 3);
    CHECK(files.count("main.cpp") == 1);
    CHECK(files.count("image_data.hpp") == 1);
    CHECK(files.count("README.md") == 1);
}

TEST_CASE("identical inputs produce byte-identical projects", "[generator][project-writer]") {
    ledart::test::TempDir first;
    ledart::test::TempDir second;
    const auto first_diagnostics =
        write_project(first.path() / "app", kSourceMeta, kFittedMeta, pattern_pixels());
    const auto second_diagnostics =
        write_project(second.path() / "app", kSourceMeta, kFittedMeta, pattern_pixels());
    REQUIRE(first_diagnostics.empty());
    REQUIRE(second_diagnostics.empty());

    const std::map<std::string, std::string> first_files = read_files(first.path() / "app");
    const std::map<std::string, std::string> second_files = read_files(second.path() / "app");
    REQUIRE(first_files.size() == 3);
    REQUIRE(second_files.size() == 3);
    for (const auto& entry : first_files) {
        INFO(entry.first);
        CHECK(second_files.at(entry.first) == entry.second);
    }

    // Writing over an existing project is stable too.
    const auto rewrite_diagnostics =
        write_project(first.path() / "app", kSourceMeta, kFittedMeta, pattern_pixels());
    REQUIRE(rewrite_diagnostics.empty());
    CHECK(read_files(first.path() / "app") == first_files);
}

TEST_CASE("image_data.hpp embeds the pixels row-major", "[generator][project-writer]") {
    ledart::test::TempDir dir;
    const std::vector<std::uint8_t> pixels = pattern_pixels();
    REQUIRE(write_project(dir.path() / "app", kSourceMeta, kFittedMeta, pixels).empty());

    const std::string header = read_files(dir.path() / "app").at("image_data.hpp");
    CHECK_THAT(header, ContainsSubstring("constexpr int kImageWidth = 64;"));
    CHECK_THAT(header, ContainsSubstring("constexpr int kImageHeight = 32;"));
    CHECK_THAT(header, ContainsSubstring("kImagePixels[6144]"));

    const std::vector<std::uint8_t> embedded = extract_pixels(header);
    REQUIRE(embedded.size() == pixels.size());
    CHECK(embedded == pixels);
}

TEST_CASE("main.cpp defines the application contract hooks", "[generator][project-writer]") {
    ledart::test::TempDir dir;
    REQUIRE(write_project(dir.path() / "app", kSourceMeta, kFittedMeta, pattern_pixels()).empty());

    const std::string main_cpp = read_files(dir.path() / "app").at("main.cpp");
    CHECK_THAT(main_cpp, ContainsSubstring("#include \"ledart_app.hpp\""));
    CHECK_THAT(main_cpp, ContainsSubstring("#include \"image_data.hpp\""));
    CHECK_THAT(main_cpp, ContainsSubstring("extern \"C\" void ledart_app_setup(ledart::Canvas&"));
    CHECK_THAT(main_cpp, ContainsSubstring("extern \"C\" void ledart_app_frame(ledart::Canvas&"));
    CHECK_THAT(main_cpp, ContainsSubstring("canvas.set_pixel"));
    CHECK_THAT(main_cpp, ContainsSubstring("kImagePixels"));
}

TEST_CASE("README documents provenance, placement, and run commands",
          "[generator][project-writer]") {
    ledart::test::TempDir dir;
    REQUIRE(write_project(dir.path() / "app", kSourceMeta, kFittedMeta, pattern_pixels()).empty());

    const std::string readme = read_files(dir.path() / "app").at("README.md");
    CHECK_THAT(readme, ContainsSubstring("png"));
    CHECK_THAT(readme, ContainsSubstring("8 x 4"));
    CHECK_THAT(readme, ContainsSubstring("64 x 32"));
    CHECK_THAT(readme, ContainsSubstring("0, 0"));
    CHECK_THAT(readme, ContainsSubstring("v1-baseline"));
    CHECK_THAT(readme, ContainsSubstring("--target simulator"));
    CHECK_THAT(readme, ContainsSubstring("--target hardware-baseline"));
}

TEST_CASE("unwritable out dir fails without writing files", "[generator][project-writer]") {
    ledart::test::TempDir dir;
    // A regular file blocks the directory path, so creation must fail.
    dir.write("blocked");
    const std::filesystem::path out_dir = dir.path() / "blocked" / "nested";

    const auto diagnostics = write_project(out_dir, kSourceMeta, kFittedMeta, pattern_pixels());
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("cannot create output directory"));
    CHECK_THAT(diagnostics[0].message, ContainsSubstring(out_dir.string()));

    for (const char* name : {"main.cpp", "image_data.hpp", "README.md"}) {
        INFO(name);
        CHECK_FALSE(std::filesystem::exists(dir.path() / "blocked" / name));
    }
}

TEST_CASE("wrong-sized pixel buffer is rejected without writing files",
          "[generator][project-writer]") {
    ledart::test::TempDir dir;
    const auto diagnostics = write_project(dir.path() / "app", kSourceMeta, kFittedMeta,
                                           std::vector<std::uint8_t>{1, 2, 3});
    REQUIRE_FALSE(diagnostics.empty());
    CHECK_THAT(diagnostics[0].message, ContainsSubstring("6144"));
    CHECK_FALSE(std::filesystem::exists(dir.path() / "app" / "main.cpp"));
    CHECK_FALSE(std::filesystem::exists(dir.path() / "app" / "image_data.hpp"));
    CHECK_FALSE(std::filesystem::exists(dir.path() / "app" / "README.md"));
}

TEST_CASE("a failed write leaves no partial artifacts and no staging directory",
          "[generator][project-writer]") {
    // Assumes a non-root test process: without write permission the merge step
    // fails and the staged project must be cleaned up completely.
    ledart::test::TempDir dir;
    const std::filesystem::path out_dir = dir.path() / "app";
    std::filesystem::create_directories(out_dir);
    const std::filesystem::perms original = std::filesystem::status(out_dir).permissions();
    std::filesystem::permissions(out_dir, std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::remove);

    const auto diagnostics = write_project(out_dir, kSourceMeta, kFittedMeta, pattern_pixels());

    // Restore permissions so the TempDir destructor can remove the tree.
    std::filesystem::permissions(out_dir, original);

    REQUIRE_FALSE(diagnostics.empty());
    CHECK(std::filesystem::is_empty(out_dir));
    CHECK_FALSE(std::filesystem::exists(dir.path() / "app.ledart-tmp"));
}
