/**
 * @file suite_plants.cpp
 * @brief Параметризованные модульные тесты объектов управления варианта 10 (1.10, 2.2, 3.4).
 */

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <vector>

#include "Variant10Plants.hpp"

using tmau::as06811::ClampPlant22;
using tmau::as06811::DiscretePlant110;
using tmau::as06811::QuadraticEulerPlant34;

namespace {

struct PlantStepCase {
    double u1;
    double u2;
    double u3;
    double expectedY3;
};

class Discrete110ParamTest : public ::testing::TestWithParam<PlantStepCase> {};

TEST_P(Discrete110ParamTest, AppliesTwoTickInputDelay) {
    const PlantStepCase tc = GetParam();
    DiscretePlant110 plant(0.6, 1.0, 0.5);

    const double y1 = plant.advance(tc.u1);
    const double y2 = plant.advance(tc.u2);
    const double y3 = plant.advance(tc.u3);

    EXPECT_NEAR(y1, 1.0 * tc.u1, 1e-9);
    EXPECT_NEAR(y2, 0.6 * y1 + 1.0 * tc.u2, 1e-9);
    EXPECT_NEAR(y3, tc.expectedY3, 1e-9);
}

INSTANTIATE_TEST_SUITE_P(
    Variant10DelayCases,
    Discrete110ParamTest,
    ::testing::Values(
        PlantStepCase{4.0, 2.0, 1.0, 0.6 * (0.6 * 4.0 + 2.0) + 1.0 * 1.0 + 0.5 * 4.0},
        PlantStepCase{-3.0, 0.0, 5.0, 0.6 * (0.6 * -3.0) + 1.0 * 5.0 + 0.5 * -3.0}
    )
);

TEST(Variant10PlantsSuite, ClampPlantSaturatesInputChannel) {
    ClampPlant22 plant(0.5, 2.0, -30.0, 30.0);

    EXPECT_DOUBLE_EQ(plant.advance(100.0), 60.0);
    EXPECT_DOUBLE_EQ(plant.advance(-99.0), 0.5 * 60.0 + 2.0 * (-30.0));

    plant.restart();
    EXPECT_DOUBLE_EQ(plant.advance(5.0), 10.0);
    EXPECT_EQ(plant.slug(), "Plant_2_2");
    EXPECT_FALSE(plant.title().empty());
    EXPECT_FALSE(plant.describeFormula().empty());
}

TEST(Variant10PlantsSuite, QuadraticEulerIntegratesNonlinearCooling) {
    QuadraticEulerPlant34 plant(0.002, 0.2, 0.1);
    const double y1 = plant.advance(20.0);
    const double expectedY1 = 0.0 + 0.1 * (-0.002 * 0.0 + 0.2 * 20.0);
    EXPECT_NEAR(y1, expectedY1, 1e-9);

    const double y2 = plant.advance(20.0);
    const double expectedY2 = y1 + 0.1 * (-0.002 * y1 * y1 + 0.2 * 20.0);
    EXPECT_NEAR(y2, expectedY2, 1e-9);

    plant.restart();
    EXPECT_DOUBLE_EQ(plant.advance(0.0), 0.0);
    EXPECT_EQ(plant.slug(), "Plant_3_4");
}

TEST(Variant10PlantsSuite, RejectsInvalidPlantConfiguration) {
    EXPECT_THROW(QuadraticEulerPlant34(0.002, 0.2, 0.0), std::invalid_argument);
    EXPECT_THROW(QuadraticEulerPlant34(0.002, 0.2, -0.1), std::invalid_argument);
    EXPECT_THROW(ClampPlant22(0.5, 2.0, 40.0, -10.0), std::invalid_argument);
    EXPECT_THROW(DiscretePlant110(std::nan(""), 1.0, 0.5), std::invalid_argument);
}

} // namespace
