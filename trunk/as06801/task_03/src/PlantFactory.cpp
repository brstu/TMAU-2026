/**
 * @file PlantFactory.cpp
 * @brief Реализация фабрики объектов и предустановок регулятора.
 */

#include "PlantFactory.h"

namespace tmau::as06801 {

std::unique_ptr<Model> makeDefaultPlant(PlantKind kind) {
    switch (kind) {
        case PlantKind::Linear13: return std::make_unique<LinearModel13>(0.5, 0.2, 0.5);
        case PlantKind::Relay27: return std::make_unique<RelayModel27>(0.8, 0.5, 0.1);
        case PlantKind::Decay31: return std::make_unique<DecayModel31>(1.0, 1.0);
    }
    return makeDefaultPlant(PlantKind::Linear13);
}

std::vector<PlantPreset> defaultPresets() {
    return {
        {PlantKind::Linear13, "1.3", "Model 1.3 (линейная, 2-й порядок)", 60.0, 20.0, 0.1,
         {0.5, 10.0, 0.025, 0.0, 100.0}},
        {PlantKind::Relay27, "2.7", "Model 2.7 (реле с гистерезисом)", 2.5, 0.0, 0.1,
         {2.0, 0.2, 0.0, -100.0, 100.0}},
        {PlantKind::Decay31, "3.1", "Model 3.1 (линейный распад, Эйлер)", 60.0, 20.0, 0.1,
         {2.0, 5.0, 0.05, 0.0, 100.0}},
    };
}

const PlantPreset* findPreset(const std::vector<PlantPreset>& presets, std::string_view name) {
    for (const PlantPreset& preset : presets) {
        if (std::string_view(preset.cliName) == name) {
            return &preset;
        }
    }
    return nullptr;
}

}  // namespace tmau::as06801
