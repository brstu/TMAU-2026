/**
 * @file plant_factory_tests.cpp
 * @brief Unit tests for the plant factory and the reused laboratory work No. 1 models.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "plant_factory.hpp"

namespace {

using tmau::PlantConfig;
using tmau::PlantType;

TEST(PlantFactoryTest, LinearPlantMatchesDifferenceEquation) {
    PlantConfig config = tmau::defaultPlantConfig(PlantType::Linear);
    config.a1 = 0.5;
    config.a2 = 0.2;
    config.b1 = 0.3;
    config.b2 = 0.1;

    const auto plant = tmau::createPlant(config);
    ASSERT_NE(plant, nullptr);

    // 0.5*2 + 0.2*1 + 0.3*3 + 0.1*4 = 2.5
    EXPECT_DOUBLE_EQ(plant->next_step(2.0, 1.0, 3.0, 4.0), 2.5);
}

TEST(PlantFactoryTest, NonlinearPlantSaturatesActuator) {
    PlantConfig config = tmau::defaultPlantConfig(PlantType::Nonlinear);
    config.nonlinearA = 0.5;
    config.nonlinearB = 2.0;
    config.actuatorMin = -1.0;
    config.actuatorMax = 1.0;

    const auto plant = tmau::createPlant(config);
    ASSERT_NE(plant, nullptr);

    // 0.5*1 + 2*1 = 2.5 (the control signal is saturated at 1)
    EXPECT_DOUBLE_EQ(plant->next_step(1.0, 0.0, 5.0, 0.0), 2.5);
    // 0.5*1 + 2*(-1) = -1.5 (the control signal is saturated at -1)
    EXPECT_DOUBLE_EQ(plant->next_step(1.0, 0.0, -5.0, 0.0), -1.5);
    // Inside the linear zone: 0.5*1 + 2*0.25 = 1.0
    EXPECT_DOUBLE_EQ(plant->next_step(1.0, 0.0, 0.25, 0.0), 1.0);
}

TEST(PlantFactoryTest, DifferentialPlantUsesExplicitEuler) {
    PlantConfig config = tmau::defaultPlantConfig(PlantType::Differential);
    config.differentialA = 1.0;
    config.differentialB = 2.0;
    config.differentialDt = 0.1;

    const auto plant = tmau::createPlant(config);
    ASSERT_NE(plant, nullptr);

    // y_next = 1 + 0.1*(1*1^3 + 2*3) = 1.7
    EXPECT_DOUBLE_EQ(plant->next_step(1.0, 0.0, 3.0, 0.0), 1.7);
}

TEST(PlantFactoryTest, DefaultConfigsAreFiniteAndTyped) {
    for (const PlantType type :
         {PlantType::Linear, PlantType::Nonlinear, PlantType::Differential}) {
        const PlantConfig config = tmau::defaultPlantConfig(type);
        EXPECT_EQ(config.type, type);
        EXPECT_TRUE(std::isfinite(config.a1));
        EXPECT_TRUE(std::isfinite(config.a2));
        EXPECT_TRUE(std::isfinite(config.b1));
        EXPECT_TRUE(std::isfinite(config.b2));
        EXPECT_TRUE(std::isfinite(config.nonlinearA));
        EXPECT_TRUE(std::isfinite(config.differentialA));
    }
}

TEST(PlantFactoryTest, RejectsInvalidNonlinearLimits) {
    PlantConfig config = tmau::defaultPlantConfig(PlantType::Nonlinear);
    config.actuatorMin = 1.0;
    config.actuatorMax = -1.0;
    EXPECT_THROW(tmau::createPlant(config), std::invalid_argument);
}

TEST(PlantFactoryTest, RejectsInvalidDifferentialStep) {
    PlantConfig config = tmau::defaultPlantConfig(PlantType::Differential);
    config.differentialDt = 0.0;
    EXPECT_THROW(tmau::createPlant(config), std::invalid_argument);
}

TEST(PlantFactoryTest, PlantNamesAreNotEmpty) {
    EXPECT_FALSE(tmau::plantTypeName(PlantType::Linear).empty());
    EXPECT_FALSE(tmau::plantTypeName(PlantType::Nonlinear).empty());
    EXPECT_FALSE(tmau::plantTypeName(PlantType::Differential).empty());
}

} // namespace
