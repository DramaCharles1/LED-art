#include "application_source_package.hpp"

#include <filesystem>
#include <system_error>

namespace ledart {

namespace {

namespace fs = std::filesystem;

// True when `entry` is a relative path that resolves (after symlink and `..` resolution) to a
// regular file inside `root`.
bool entry_exists_under_root(const std::string& root, const std::string& entry) {
    if (root.empty() || entry.empty()) {
        return false;
    }
    const fs::path entry_path(entry);
    if (entry_path.is_absolute()) {
        return false;
    }

    std::error_code ec;
    const fs::path base = fs::weakly_canonical(fs::path(root), ec);
    if (ec || !fs::is_directory(base, ec)) {
        return false;
    }
    const fs::path full = fs::weakly_canonical(base / entry_path, ec);
    if (ec) {
        return false;
    }
    const fs::path relative = full.lexically_relative(base);
    if (relative.empty() || *relative.begin() == "..") {
        return false;
    }
    return fs::is_regular_file(full, ec);
}

} // namespace

std::vector<Diagnostic> ApplicationSourcePackage::validate() const {
    std::vector<Diagnostic> diagnostics;

    if (!entry_exists_under_root(source_root, entry_file)) {
        diagnostics.push_back(make_error(
            "validation", "entry_file MUST exist under source_root. entry_file '" + entry_file +
                              "' was not found under source_root '" + source_root + "'."));
    }
    if (!is_supported_target(build_profile)) {
        diagnostics.push_back(make_error("validation",
                                         "build_profile MUST be one of supported v1 target values. "
                                         "Use 'simulator' or 'hardware-baseline'."));
    }
    return diagnostics;
}

} // namespace ledart
