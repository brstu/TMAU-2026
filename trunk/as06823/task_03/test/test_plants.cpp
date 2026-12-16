#include <gtest/gtest.h>

#include "Plant.h"

#include <cmath>
#include <limits>
#include <memory>
#include <tuple>

TEST(Model16Test, CalculatesFirstStep) {
    Model16Config config{
        0.5,
        0.2,
        0.1,
        2.0
    };

    Model16 model(config);
    model.reset(1.0);

    const double result = model.step(3.0, 4.0);

    EXPECT_NEAR(result, 14.8, 1e-10);
}

TEST(Model16Test, StoresPreviousStates) {
    Model16Config config{
        0.5,
        0.2,
        0.1,
        2.0
    };

    Model16 model(config);
    model.reset(1.0);

    model.step(3.0, 4.0);

    EXPECT_NEAR(
        model.step(3.0, 4.0),
        21.7,
        1e-10
    );
}

TEST(Model16Test, ResetsAllStates) {
    Model16 model;

    model.reset(5.0);

    EXPECT_DOUBLE_EQ(model.value(), 5.0);
}

TEST(Model28Test, CalculatesNonlinearStep) {
    Model28Config config{
        0.5,
        2.0,
        0.1
    };

    Model28 model(config);
    model.reset(1.0);

    const double result = model.step(2.0, 1.0);

    EXPECT_NEAR(
        result,
        6.0 + 0.1 * std::sin(3.0),
        1e-10
    );
}

TEST(Model28Test, ResetsState) {
    Model28 model;

    model.reset(7.0);

    EXPECT_DOUBLE_EQ(model.value(), 7.0);
}

TEST(Model310Test, CalculatesEulerStep) {
    Model310Config config{
        2.0,
        1.0,
        0.1
    };

    Model310 model(config);
    model.reset(3.0);

    EXPECT_NEAR(
        model.step(4.0, 5.0),
        3.4,
        1e-10
    );
}

TEST(Model310Test, ResetsState) {
    Model310 model;

    model.reset(12.0);

    EXPECT_DOUBLE_EQ(model.value(), 12.0);
}

/**
 * @brief Параметризованные тесты Model 3.10.
 */
class Model310ParameterizedTest
    : public ::testing::TestWithParam<
        std::tuple<double, double, double, double,
                   double, double, double>
    > {
};

TEST_P(Model310ParameterizedTest, CalculatesDifferentParameterSets) {
    const auto& parameters = GetParam();

    const double a = std::get<0>(parameters);
    const double b = std::get<1>(parameters);
    const double dt = std::get<2>(parameters);
    const double initial = std::get<3>(parameters);
    const double control = std::get<4>(parameters);
    const double disturbance = std::get<5>(parameters);
    const double expected = std::get<6>(parameters);

    Model310 model(Model310Config{a, b, dt});
    model.reset(initial);

    EXPECT_NEAR(
        model.step(control, disturbance),
        expected,
        1e-10
    );
}

INSTANTIATE_TEST_SUITE_P(
    DifferentParameters,
    Model310ParameterizedTest,
    ::testing::Values(
        std::make_tuple(
            0.0, 1.0, 0.1, 0.0, 0.0, 0.0, 0.1
        ),
        std::make_tuple(
            1.0, 0.0, 0.1, 10.0, 5.0, 0.0, 9.5
        ),
        std::make_tuple(
            0.5, 2.0, 0.2, 4.0, 1.0, 3.0, 4.8
        )
    )
);

TEST(PlantValidationTest, RejectsNaNControl) {
    Model16 model;

    EXPECT_THROW(
        model.step(
            std::numeric_limits<double>::quiet_NaN()
        ),
        std::invalid_argument
    );
}

TEST(PlantValidationTest, RejectsInvalidEulerTimeStep) {
    Model310Config config;
    config.dt = -0.1;

    EXPECT_THROW(
        Model310 model(config),
        std::invalid_argument
    );
}

TEST(PlantValidationTest, DetectsCalculationOverflow) {
    Model310Config config{
        0.0,
        1e308,
        2.0
    };

    Model310 model(config);

    EXPECT_THROW(
        model.step(0.0),
        PlantCalculationError
    );
}

TEST(PlantFactoryTest, CreatesAllModels) {
    EXPECT_EQ(
        createPlant(PlantType::Model16)->name(),
        "Model 1.6"
    );

    EXPECT_EQ(
        createPlant(PlantType::Model28)->name(),
        "Model 2.8"
    );

    EXPECT_EQ(
        createPlant(PlantType::Model310)->name(),
        "Model 3.10"
    );
}

TEST(PlantFactoryTest, RejectsUnknownPlantType) {
    EXPECT_THROW(
        createPlant(static_cast<PlantType>(99)),
        std::invalid_argument
    );
}

TEST(PlantCloneTest, CreatesIndependentCopy) {
    Model16 original;
    original.reset(5.0);

    auto copy = original.clone();

    EXPECT_DOUBLE_EQ(copy->value(), 0.0);

    original.reset(10.0);

    EXPECT_DOUBLE_EQ(copy->value(), 0.0);
    EXPECT_DOUBLE_EQ(original.value(), 10.0);
}