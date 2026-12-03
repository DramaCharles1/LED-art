#pragma once

#include "diagnostics.hpp"
#include "parity_result.hpp"

#include <string>
#include <vector>

namespace ledart {

// `$LEDART_PARITY_STORE` when set, otherwise `.ledart/parity-results.tsv` under the working
// directory.
std::string default_parity_store_path();

// File-based record of parity sign-offs: one tab-separated line per result, appended in the order
// recorded. Tabs, newlines, and backslashes inside fields are escaped, so the file stays one
// record per line.
class ParityStore {
public:
    explicit ParityStore(std::string path);

    const std::string& path() const { return path_; }

    // Reads every recorded result. A missing file is an empty store. Returns false and appends a
    // diagnostic when the file cannot be read or a line is malformed.
    bool load(std::vector<ParityResult>& results, std::vector<Diagnostic>& diagnostics) const;

    // Validates `result` and appends it. Returns false and appends diagnostics when `result` is
    // not a complete sign-off or the file cannot be written; the store is left unchanged.
    bool append(const ParityResult& result, std::vector<Diagnostic>& diagnostics) const;

private:
    std::string path_;
};

} // namespace ledart
