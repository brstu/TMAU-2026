#include "plant_models.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <memory>

namespace lab03 {
namespace {

TEST(PlantModelsSuite, LinearDelayPlant110TracksTwoStepDelay) {
    LinearDelayPlant110 plant(0.5, 2.0, 3.0, 0.0);
    EXPECT_DOUBLE_EQ(plant.currentOutput(), 0.0);

    // tau = 0 -> y(1) = 0.5*0 + 2*1 + 3*0 = 2.0
    EXPECT_DOUBLE_EQ(plant.step(1.0, 1.0), 2.0);
    // tau = 1 -> y(2) = 0.5*2 + 2*0 + 3*0 = 1.0
    EXPECT_DOUBLE_EQ(plant.step(0.0, 1.0), 1.0);
    // tau = 2 -> y(3) = 0.5*1 + 2*0 + 3*1 = 3.5 (включается u(0) = 1.0)
    EXPECT_DOUBLE_EQ(plant.step(0.0, 1.0), 3.5);

    plant.reset(4.0);
    EXPECT_DOUBLE_EQ(plant.currentOutput(), 4.0);
    EXPECT_EQ(plant.description().substr(0, 10), "Model 1.10");
}

TEST(PlantModelsSuite, NonlinearCosLogPlant24EvaluatesFormula) {
    NonlinearCosLogPlant24 plant(2.0, 3.0, 1.0);
    const double expected = 2.0 * 1.0 * std::cos(1.0) + 3.0 * std::log1p(2.0);
    EXPECT_NEAR(plant.step(-2.0, 0.5), expected, 1e-12);
    EXPECT_NEAR(plant.currentOutput(), expected, 1e-12);

    plant.reset(0.0);
    EXPECT_DOUBLE_EQ(plant.step(0.0, 0.5), 0.0);
    EXPECT_EQ(plant.description().substr(0, 9), "Model 2.4");
}

TEST(PlantModelsSuite, DifferentialQuadraticPlant38EulerStepAndEquilibrium) {
    DifferentialQuadraticPlant38 plant(0.2, 0.05, 1.5, 2.0);
    // dy/dt = -0.2*2 - 0.05*4 + 1.5*4 = -0.4 - 0.2 + 6.0 = 5.4; y(1) = 2.0 + 0.1 * 5.4 = 2.54
    EXPECT_NEAR(plant.step(4.0, 0.1), 2.54, 1e-12);

    // Стационарная точка при u = 1.0: 0.05*y^2 + 0.2*y - 1.5 = 0 -> y = (-0.2 + sqrt(0.04 + 0.3)) / 0.1
    const double eqY = (-0.2 + std::sqrt(0.34)) / 0.1;
    plant.reset(eqY);
    EXPECT_NEAR(plant.step(1.0, 0.25), eqY, 1e-12);
    EXPECT_EQ(plant.description().substr(0, 9), "Model 3.8");
}

TEST(PlantModelsSuite, ThrowsOnInvalidParametersAndTimeSteps) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(LinearDelayPlant110(inf, 1.0, 1.0), PlantDomainError);
    EXPECT_THROW(NonlinearCosLogPlant24(1.0, nanVal), PlantDomainError);
    EXPECT_THROW(DifferentialQuadraticPlant38(1.0, 1.0, inf), PlantDomainError);

    DifferentialQuadraticPlant38 validPlant(0.1, 0.01, 1.0, 1.0);
    EXPECT_THROW(validPlant.step(1.0, 0.0), PlantDomainError);
    EXPECT_THROW(validPlant.step(1.0, -0.5), PlantDomainError);
    EXPECT_THROW(validPlant.step(inf, 0.1), PlantDomainError);
    EXPECT_THROW(validPlant.reset(nanVal), PlantDomainError);
}

} // namespace
} // namespace lab03
