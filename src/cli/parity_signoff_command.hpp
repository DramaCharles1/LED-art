#pragma once

#include "command_dispatch.hpp"
#include "parity_store.hpp"

#include <iosfwd>

namespace ledart::cli {

// `ledart parity signoff ...`: records an explicit accepted/rejected sign-off for one reference
// scenario in `store` (v1 allows self-sign-off by the single operator). Rejects unknown scenarios
// and incomplete sign-offs without touching the store.
int parity_signoff_command(const ParitySignoffOptions& options, const ParityStore& store,
                           std::ostream& out, std::ostream& err);

// Same, using the store at default_parity_store_path().
int parity_signoff_command(const ParitySignoffOptions& options, std::ostream& out,
                           std::ostream& err);

} // namespace ledart::cli
