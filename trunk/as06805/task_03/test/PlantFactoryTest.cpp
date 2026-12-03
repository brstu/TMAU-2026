#include <gtest/gtest.h>

#include <stdexcept>

#include "FrictionPlant.h"
#include "LinearPlant.h"
#include "OdePlant.h"
#include "PlantFactory.h"

namespace {

using namespace tmau::control;

TEST(PlantFactoryTest, DefaultsForAllPlants) {
    const PlantDefaults& linear = defaultsFor(PlantKind::LinearSecondOrder);
    EXPECT_DOUBLE_EQ(linear.gains.kp, 0.5);
    EXPECT_DOUBLE_EQ(linear.gains.ki, 0.2);
    EXPECT_DOUBLE_EQ(linear.gains.kd, 0.02);
    EXPECT_DOUBLE_EQ(linear.sampleTime, 1.0);

    const PlantDefaults& friction = defaultsFor(PlantKind::Friction);
    EXPECT_DOUBLE_EQ(friction.gains.kp, 2.5);
    EXPECT_DOUBLE_EQ(friction.gains.ki, 0.3);
    EXPECT_DOUBLE_EQ(friction.gains.kd, 0.1);
    EXPECT_DOUBLE_EQ(friction.sampleTime, 1.0);

    const PlantDefaults& ode = defaultsFor(PlantKind::FirstOrderOde);
    EXPECT_DOUBLE_EQ(ode.gains.kp, 2.0);
    EXPECT_DOUBLE_EQ(ode.gains.ki, 1.5);
    EXPECT_DOUBLE_EQ(ode.gains.kd, 0.05);
    EXPECT_DOUBLE_EQ(ode.sampleTime, 0.1);
}

TEST(PlantFactoryTest, CreatesConcreteTypes) {
    EXPECT_NE(dynamic_cast<LinearPlant*>(
                  createPlant(PlantKind::LinearSecondOrder).get()),
              nullptr);
    EXPECT_NE(dynamic_cast<FrictionPlant*>(createPlant(PlantKind::Friction).get()),
              nullptr);
    EXPECT_NE(dynamic_cast<OdePlant*>(createPlant(PlantKind::FirstOrderOde).get()),
              nullptr);
}

TEST(PlantFactoryTest, UsesDefaultSampleTime) {
    auto linear = createPlant(PlantKind::LinearSecondOrder);
    auto friction = createPlant(PlantKind::Friction);
    auto ode = createPlant(PlantKind::FirstOrderOde);
    EXPECT_DOUBLE_EQ(linear->sampleTime(), 1.0);
    EXPECT_DOUBLE_EQ(friction->sampleTime(), 1.0);
    EXPECT_DOUBLE_EQ(ode->sampleTime(), 0.1);
}

TEST(PlantFactoryTest, AcceptsCustomSampleTime) {
    auto ode = createPlant(PlantKind::FirstOrderOde, 0.05);
    EXPECT_DOUBLE_EQ(ode->sampleTime(), 0.05);
    EXPECT_TRUE(ode->description().find("0.05") != std::string::npos);
}

TEST(PlantFactoryTest, RejectsNegativeSampleTime) {
    EXPECT_THROW(createPlant(PlantKind::LinearSecondOrder, -0.1),
                 std::invalid_argument);
}

TEST(PlantFactoryTest, RejectsUnknownPlantKind) {
    const auto unknown = static_cast<PlantKind>(99);
    EXPECT_THROW(defaultsFor(unknown), std::invalid_argument);
    EXPECT_THROW(createPlant(unknown), std::invalid_argument);
}

TEST(PlantFactoryTest, DescriptionsAreNotEmpty) {
    for (PlantKind kind : {PlantKind::LinearSecondOrder, PlantKind::Friction,
                           PlantKind::FirstOrderOde}) {
        EXPECT_FALSE(createPlant(kind)->description().empty());
        EXPECT_FALSE(plantDisplayName(kind).empty());
        EXPECT_FALSE(toString(kind).empty());
    }
}

}  // namespace
