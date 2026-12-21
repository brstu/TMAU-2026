// Тесты фабрики объектов и предустановок варианта 13.
#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "Model.h"
#include "PlantFactory.h"
#include "test_utils.hpp"

using namespace tmau::as06801;
using test_utils::near;

TEST(PlantFactoryTest, CreatesAllThreePlantsWithExpectedIds) {
    const std::unique_ptr<Model> linear = makeDefaultPlant(PlantKind::Linear13);
    const std::unique_ptr<Model> relay = makeDefaultPlant(PlantKind::Relay27);
    const std::unique_ptr<Model> decay = makeDefaultPlant(PlantKind::Decay31);
    ASSERT_NE(linear, nullptr);
    ASSERT_NE(relay, nullptr);
    ASSERT_NE(decay, nullptr);
    EXPECT_EQ(linear->id(), "1.3");
    EXPECT_EQ(relay->id(), "2.7");
    EXPECT_EQ(decay->id(), "3.1");
}

TEST(PlantFactoryTest, PresetsCoverVariantAndHaveValidPid) {
    const std::vector<PlantPreset> presets = defaultPresets();
    ASSERT_EQ(presets.size(), 3U);
    EXPECT_NE(findPreset(presets, "1.3"), nullptr);
    EXPECT_NE(findPreset(presets, "2.7"), nullptr);
    EXPECT_NE(findPreset(presets, "3.1"), nullptr);
    EXPECT_EQ(findPreset(presets, "1.1"), nullptr);
    EXPECT_EQ(findPreset(presets, "unknown"), nullptr);
    for (const PlantPreset& preset : presets) {
        EXPECT_GT(preset.dt, 0.0);
        EXPECT_FALSE(preset.label.empty());
        EXPECT_NO_THROW(PidController(preset.pid, preset.dt));
    }
}

TEST(PlantFactoryTest, PresetLinearReachesSetpointInModeB) {
    const PlantPreset* preset = findPreset(defaultPresets(), "1.3");
    ASSERT_NE(preset, nullptr);
    const std::unique_ptr<Model> model = makeDefaultPlant(preset->kind);
    PidController pid(preset->pid, preset->dt);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::UntilError;
    cfg.tolerance = 0.5;
    cfg.maxSteps = 5000;
    cfg.setpoint = preset->setpoint;
    cfg.initialOutput = preset->initialOutput;
    cfg.dt = preset->dt;

    const SimulationResult result = simulate(*model, pid, cfg);
    EXPECT_TRUE(result.reachedTolerance);
    EXPECT_EQ(result.reason, StopReason::ToleranceReached);
    EXPECT_LE(std::abs(result.samples.back().error), cfg.tolerance);
}

TEST(PlantFactoryTest, PresetDecayReachesSetpointInModeB) {
    const PlantPreset* preset = findPreset(defaultPresets(), "3.1");
    ASSERT_NE(preset, nullptr);
    const std::unique_ptr<Model> model = makeDefaultPlant(preset->kind);
    PidController pid(preset->pid, preset->dt);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::UntilError;
    cfg.tolerance = 0.1;
    cfg.maxSteps = 5000;
    cfg.setpoint = preset->setpoint;
    cfg.initialOutput = preset->initialOutput;
    cfg.dt = preset->dt;

    const SimulationResult result = simulate(*model, pid, cfg);
    EXPECT_TRUE(result.reachedTolerance);
    EXPECT_LE(std::abs(result.samples.back().error), cfg.tolerance);
}

TEST(PlantFactoryTest, PresetRelayHoldsSetpointWithoutOvershoot) {
    const PlantPreset* preset = findPreset(defaultPresets(), "2.7");
    ASSERT_NE(preset, nullptr);
    const std::unique_ptr<Model> model = makeDefaultPlant(preset->kind);
    PidController pid(preset->pid, preset->dt);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::FixedSteps;
    cfg.steps = 50;
    cfg.setpoint = preset->setpoint;
    cfg.initialOutput = preset->initialOutput;
    cfg.dt = preset->dt;

    const SimulationResult result = simulate(*model, pid, cfg);
    for (const Sample& s : result.samples) {
        EXPECT_LE(std::abs(s.error), 2.5 + 1e-9);
    }
    EXPECT_TRUE(near(result.samples.back().output, preset->setpoint, 1e-3));
}
