#include "reference_scenarios.hpp"

namespace ledart {

const std::vector<ReferenceScenario>& reference_scenarios() {
    static const std::vector<ReferenceScenario> scenarios{
        {"scenario-01", "Scrolling rainbow", "example1"},
        {"scenario-02", "Bouncing ball with fading trail", "example2"},
        {"scenario-03", "Generated static image", "generated-image"},
    };
    return scenarios;
}

const ReferenceScenario* find_reference_scenario(std::string_view id) {
    for (const ReferenceScenario& scenario : reference_scenarios()) {
        if (scenario.id == id) {
            return &scenario;
        }
    }
    return nullptr;
}

std::vector<std::string> reference_scenario_ids() {
    std::vector<std::string> ids;
    for (const ReferenceScenario& scenario : reference_scenarios()) {
        ids.push_back(scenario.id);
    }
    return ids;
}

} // namespace ledart
