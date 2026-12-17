#include <gtest/gtest.h>

#include "PIDController.h"

#include <limits>
#include <stdexcept>

/**
 * @brief Общие настройки тестов ПИД-регулятора.
 */
class PIDControllerTest : public ::testing::Test {
protected:
    PIDConfig config;

    void SetUp() override {
        config.kp = 2.0;
        config.ki = 0.0;
        config.kd = 0.0;
        config.dt = 0.1;
        config.minOutput = -100.0;
        config.maxOutput = 100.0;
    }
};

TEST_F(PIDControllerTest, CalculatesProportionalOutput) {
    PIDController controller(config);

    EXPECT_DOUBLE_EQ(
        controller.calculate(10.0, 0.0),
        20.0
    );
}

TEST_F(PIDControllerTest, UpdatesOutputWhenErrorChanges) {
    PIDController controller(config);

    controller.calculate(10.0, 0.0);

    EXPECT_DOUBLE_EQ(
        controller.calculate(10.0, 2.0),
        16.0
    );
}

TEST(PIDIntegralTest, AccumulatesIntegralOutput) {
    PIDConfig config;
    config.kp = 0.0;
    config.ki = 2.0;
    config.kd = 0.0;
    config.dt = 0.5;

    PIDController controller(config);

    EXPECT_DOUBLE_EQ(
        controller.calculate(4.0, 0.0),
        4.0
    );

    EXPECT_DOUBLE_EQ(
        controller.calculate(4.0, 0.0),
        8.0
    );

    EXPECT_DOUBLE_EQ(
        controller.calculate(2.0, 0.0),
        10.0
    );
}

TEST(PIDDerivativeTest, CalculatesDerivativeOutput) {
    PIDConfig config;
    config.kp = 0.0;
    config.ki = 0.0;
    config.kd = 1.0;
    config.dt = 0.5;

    PIDController controller(config);

    EXPECT_DOUBLE_EQ(
        controller.calculate(2.0, 0.0),
        4.0
    );

    EXPECT_DOUBLE_EQ(
        controller.calculate(3.0, 0.0),
        2.0
    );

    EXPECT_DOUBLE_EQ(
        controller.calculate(5.0, 0.0),
        4.0
    );
}

TEST_F(PIDControllerTest, LimitsOutput) {
    config.kp = 10.0;
    config.maxOutput = 5.0;

    PIDController controller(config);

    EXPECT_DOUBLE_EQ(
        controller.calculate(10.0, 0.0),
        5.0
    );
}

TEST_F(PIDControllerTest, ResetClearsHistory) {
    PIDController controller(config);

    controller.calculate(10.0, 0.0);
    controller.reset();

    EXPECT_DOUBLE_EQ(controller.getOutput(), 0.0);
    EXPECT_DOUBLE_EQ(controller.getError(), 0.0);

    EXPECT_DOUBLE_EQ(
        controller.calculate(10.0, 0.0),
        20.0
    );
}

TEST_F(PIDControllerTest, ResetSetsInitialOutput) {
    PIDController controller(config);

    controller.reset(3.0);

    EXPECT_DOUBLE_EQ(controller.getOutput(), 3.0);
}

TEST_F(PIDControllerTest, RejectsNaNSetpoint) {
    PIDController controller(config);

    EXPECT_THROW(
        controller.calculate(
            std::numeric_limits<double>::quiet_NaN(),
            0.0
        ),
        std::invalid_argument
    );
}

TEST_F(PIDControllerTest, RejectsInfiniteMeasurement) {
    PIDController controller(config);

    EXPECT_THROW(
        controller.calculate(
            20.0,
            std::numeric_limits<double>::infinity()
        ),
        std::invalid_argument
    );
}

TEST(PIDConfigurationTest, RejectsNegativeGain) {
    PIDConfig config;
    config.kp = -1.0;

    EXPECT_THROW(
        PIDController controller(config),
        std::invalid_argument
    );
}

TEST(PIDConfigurationTest, RejectsZeroTimeStep) {
    PIDConfig config;
    config.dt = 0.0;

    EXPECT_THROW(
        PIDController controller(config),
        std::invalid_argument
    );
}

TEST(PIDConfigurationTest, RejectsInvalidOutputLimits) {
    PIDConfig config;
    config.minOutput = 10.0;
    config.maxOutput = 5.0;

    EXPECT_THROW(
        PIDController controller(config),
        std::invalid_argument
    );
}

TEST_F(PIDControllerTest, RejectsNonFiniteInitialOutput) {
    PIDController controller(config);

    EXPECT_THROW(
        controller.reset(
            std::numeric_limits<double>::infinity()
        ),
        std::invalid_argument
    );
}