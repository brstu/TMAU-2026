#include <gtest/gtest.h>
#include "PIDController.h"

TEST(PIDControllerTests, AntiWindupSaturation) {
    PIDController pid(10.0, 1.0, 0.0, 0.1, 0.0, 50.0); // u_max = 50
    double u = 0.0;
    for (int i = 0; i < 50; ++i) {
        u = pid.update(100.0, 0.0); // Огромная ошибка
    }
    EXPECT_EQ(u, 50.0); // Не должно выйти за лимит
}