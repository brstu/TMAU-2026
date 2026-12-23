#include <gtest/gtest.h>
#include "discrete_pid.hpp"

using namespace var8_sau;

TEST(PidSuite, BasicProportional) {
    RegulatorCoeffs coeffs{2.0, 0.0, 0.0, -100.0, 100.0};
    DiscretePidController pid(coeffs);
    // Первый шаг: err = 10. Инкремент: 2.0 * (10 - 0) = 20. u = 0 + 20 = 20
    EXPECT_DOUBLE_EQ(pid.evaluate(10.0, 0.0, 1.0), 20.0);
}