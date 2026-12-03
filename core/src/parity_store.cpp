#include "parity_store.hpp"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <utility>

namespace ledart {

namespace {

namespace fs = std::filesystem;

constexpr const char* kHeader = "# ledart parity sign-offs v1: parity_id, scenario_id, sim_run_id, "
                                "hw_run_id, signoff_status, signed_by, notes (tab-separated)";
constexpr std::size_t kFieldCount = 7;

std::string escape(const std::string& text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
        case '\\':
            out += "\\\\";
            break;
        case '\t':
            out += "\\t";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        default:
            out += c;
        }
    }
    return out;
}

// Returns nullopt for a dangling or unknown escape sequence.
std::optional<std::string> unescape(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\\') {
            out += text[i];
            continue;
        }
        if (++i >= text.size()) {
            return std::nullopt;
        }
        switch (text[i]) {
        case '\\':
            out += '\\';
            break;
        case 't':
            out += '\t';
            break;
        case 'n':
            out += '\n';
            break;
        case 'r':
            out += '\r';
            break;
        default:
            return std::nullopt;
        }
    }
    return out;
}

std::vector<std::string> split_tabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    for (;;) {
        const std::size_t tab = line.find('\t', start);
        if (tab == std::string::npos) {
            fields.push_back(line.substr(start));
            return fields;
        }
        fields.push_back(line.substr(start, tab - start));
        start = tab + 1;
    }
}

Diagnostic store_error(const std::string& path, const std::string& problem) {
    return make_error("validation", "Parity store '" + path + "': " + problem);
}

std::optional<ParityResult> parse_record(const std::string& line) {
    const std::vector<std::string> fields = split_tabs(line);
    if (fields.size() != kFieldCount) {
        return std::nullopt;
    }
    std::array<std::string, kFieldCount> decoded;
    for (std::size_t i = 0; i < kFieldCount; ++i) {
        std::optional<std::string> value = unescape(fields[i]);
        if (!value.has_value()) {
            return std::nullopt;
        }
        decoded[i] = std::move(*value);
    }
    const std::optional<SignoffStatus> status = parse_signoff_status(decoded[4]);
    if (!status.has_value()) {
        return std::nullopt;
    }

    ParityResult result;
    result.parity_id = decoded[0];
    result.scenario_id = decoded[1];
    result.sim_run_id = decoded[2];
    result.hw_run_id = decoded[3];
    result.signoff_status = status;
    result.signed_by = decoded[5];
    result.notes = decoded[6];
    return result;
}

} // namespace

std::string default_parity_store_path() {
    const char* configured = std::getenv("LEDART_PARITY_STORE");
    if (configured != nullptr && *configured != '\0') {
        return configured;
    }
    return ".ledart/parity-results.tsv";
}

ParityStore::ParityStore(std::string path) : path_(std::move(path)) {}

bool ParityStore::load(std::vector<ParityResult>& results,
                       std::vector<Diagnostic>& diagnostics) const {
    std::error_code ec;
    if (!fs::exists(path_, ec)) {
        return true;
    }

    std::ifstream in(path_);
    if (!in) {
        diagnostics.push_back(store_error(path_, "cannot be opened for reading."));
        return false;
    }

    std::vector<ParityResult> loaded;
    std::string line;
    for (std::size_t line_number = 1; std::getline(in, line); ++line_number) {
        if (line.empty() || line.front() == '#') {
            continue;
        }
        std::optional<ParityResult> result = parse_record(line);
        if (!result.has_value()) {
            diagnostics.push_back(
                store_error(path_, "line " + std::to_string(line_number) +
                                       " is not a valid sign-off record. Fix or remove the line."));
            return false;
        }
        loaded.push_back(std::move(*result));
    }

    results.insert(results.end(), loaded.begin(), loaded.end());
    return true;
}

bool ParityStore::append(const ParityResult& result, std::vector<Diagnostic>& diagnostics) const {
    std::vector<Diagnostic> problems = result.validate();
    if (!problems.empty()) {
        diagnostics.insert(diagnostics.end(), problems.begin(), problems.end());
        return false;
    }

    std::error_code ec;
    const fs::path parent = fs::path(path_).parent_path();
    if (!parent.empty()) {
        fs::create_directories(parent, ec);
        if (ec) {
            diagnostics.push_back(store_error(path_, "cannot create directory '" + parent.string() +
                                                         "': " + ec.message()));
            return false;
        }
    }

    const bool is_new = !fs::exists(path_, ec) || fs::file_size(path_, ec) == 0;
    std::ofstream out(path_, std::ios::app);
    if (!out) {
        diagnostics.push_back(store_error(path_, "cannot be opened for writing."));
        return false;
    }
    if (is_new) {
        out << kHeader << '\n';
    }
    out << escape(result.parity_id) << '\t' << escape(result.scenario_id) << '\t'
        << escape(result.sim_run_id) << '\t' << escape(result.hw_run_id) << '\t'
        << to_string(*result.signoff_status) << '\t' << escape(result.signed_by) << '\t'
        << escape(result.notes) << '\n';
    out.flush();
    if (!out) {
        diagnostics.push_back(store_error(path_, "could not be written completely."));
        return false;
    }
    return true;
}

} // namespace ledart
