// Тесты дискретного ПИД-регулятора.
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "PidController.h"
#include "test_utils.hpp"

using namespace tmau::as06801;
using test_utils::near;

TEST(PidControllerTest, RejectsInvalidParameters) {
    EXPECT_THROW(PidController({-1.0, 0.0, 0.0, 0.0, 100.0}, 0.1), std::invalid_argument);
    EXPECT_THROW(PidController({1.0, -0.5, 0.0, 0.0, 100.0}, 0.1), std::invalid_argument);
    EXPECT_THROW(PidController({1.0, 0.0, -0.1, 0.0, 100.0}, 0.1), std::invalid_argument);
    EXPECT_THROW(PidController({1.0, 0.0, 0.0, 100.0, 0.0}, 0.1), std::invalid_argument);
    EXPECT_THROW(PidController({1.0, 0.0, 0.0, 0.0, 100.0}, 0.0), std::invalid_argument);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(PidController({nan, 0.0, 0.0, 0.0, 100.0}, 0.1), std::invalid_argument);
}

TEST(PidControllerTest, RejectsNonFiniteError) {
    PidController controller({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    EXPECT_THROW(controller.update(std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

TEST(PidControllerTest, StartsFromZeroAndClampsToLimits) {
    PidController controller({2.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    EXPECT_DOUBLE_EQ(controller.output(), 0.0);
    EXPECT_DOUBLE_EQ(controller.update(10.0), 20.0);    // Kp*(e1 - e0) = 2*10
    EXPECT_DOUBLE_EQ(controller.update(100.0), 100.0);  // насыщение сверху
}

TEST(PidControllerTest, ProportionalIncrementUsesErrorDifference) {
    // q0 = Kp; при e0 = 0: u1 = Kp*e1, u2 = u1 + Kp*(e2 - e1) = Kp*e2.
    PidController controller({3.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    EXPECT_TRUE(near(controller.update(2.0), 6.0));
    EXPECT_TRUE(near(controller.update(5.0), 15.0));
}

TEST(PidControllerTest, IntegralAccumulatesErrorTimesDt) {
    PidController controller({0.0, 4.0, 0.0, 0.0, 100.0}, 0.5);
    EXPECT_TRUE(near(controller.update(2.0), 4.0));   // 4 * 0.5 * 2 = 4
    EXPECT_TRUE(near(controller.update(2.0), 8.0));   // + 4
    EXPECT_TRUE(near(controller.update(1.0), 10.0));  // + 4 * 0.5 * 1 = 2
}

TEST(PidControllerTest, DerivativeReactsToErrorCurvature) {
    // Kd/dt*(e - 2e1 + e2) при Kd/dt = 4: e = 1 -> 4; e = 0 -> -8; e = 0 -> +4.
    PidController controller({0.0, 0.0, 2.0, -100.0, 100.0}, 0.5);
    EXPECT_TRUE(near(controller.update(1.0), 4.0));
    EXPECT_TRUE(near(controller.update(0.0), -4.0));
    EXPECT_TRUE(near(controller.update(0.0), 0.0));
}

TEST(PidControllerTest, ResetClearsState) {
    PidController controller({1.0, 2.0, 0.1, 0.0, 100.0}, 0.1);
    controller.update(5.0);
    controller.update(4.0);
    controller.reset();
    EXPECT_DOUBLE_EQ(controller.output(), 0.0);
    PidController fresh({1.0, 2.0, 0.1, 0.0, 100.0}, 0.1);
    EXPECT_DOUBLE_EQ(controller.update(3.0), fresh.update(3.0));
}

TEST(PidControllerTest, SaturatedOutputDoesNotWindUp) {
    // При постоянной большой ошибке выход удерживается на верхнем пределе.
    PidController controller({1.0, 1.0, 0.0, 0.0, 10.0}, 1.0);
    for (int i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(controller.update(20.0), 10.0);
    }
    EXPECT_DOUBLE_EQ(controller.output(), 10.0);
}

TEST(PidControllerTest, LeavesSaturationImmediatelyAfterErrorSignChange) {
    PidController controller({1.0, 1.0, 0.0, 0.0, 10.0}, 1.0);
    for (int i = 0; i < 5; ++i) {
        controller.update(20.0);
    }
    // Ошибка изменила знак: управление сразу уходит к нижнему пределу,
    // «залипшего» интеграла нет.
    EXPECT_DOUBLE_EQ(controller.update(-5.0), 0.0);
}

TEST(PidControllerTest, OutputRespectsCustomNegativeLowerLimit) {
    PidController controller({5.0, 0.0, 0.0, -100.0, 100.0}, 0.1);
    EXPECT_DOUBLE_EQ(controller.update(-30.0), -100.0);
}
