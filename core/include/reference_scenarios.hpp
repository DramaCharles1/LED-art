#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace ledart {

// A reference scenario: a fixed application whose simulator and hardware output a reviewer
// compares. Each one MUST receive an explicit parity sign-off.
// The reviewer-facing description lives in docs/hardware/parity-reference-scenarios.md.
struct ReferenceScenario {
    std::string id; // `scenario-NN`, the value of `ledart parity signoff --scenario`
    std::string title;
    std::string example; // directory under apps/examples/ holding the application
};

// The v1 reference scenario set.
const std::vector<ReferenceScenario>& reference_scenarios();

// Returns nullptr when `id` is not a reference scenario.
const ReferenceScenario* find_reference_scenario(std::string_view id);

std::vector<std::string> reference_scenario_ids();

} // namespace ledart
