#include "model.h"
#include <gtest/gtest.h>

TEST(ModelTest, DelayModelKnownValue) {
    const DelayModel model(0.8, 0.5, 2);
    std::vector<double> y{ 1.0 };
    std::vector<double> u{ 1.0 };
    // τ=0: delayed = u[-2] = 0 → y(1) = 0.8·1 + 0.5·0 = 0.8
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 0.8);
}

TEST(ModelTest, RelayModelHysteresis) {
    const RelayModel model(0.5, 1.0, 0.2);
    std::vector<double> y{ 0.5 };
    std::vector<double> u{ 0.1 };    // внутри зоны нечувствительности, y > 0 → +1
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 1.25);
}

TEST(ModelTest, DifferentialModelEulerStep) {
    const DifferentialModel model(1.0, 0.1);
    std::vector<double> y{ 0.0 };
    std::vector<double> u{ M_PI / 2.0 };   // sin(π/2) = 1
    EXPECT_NEAR(model.calculateNext(0, y, u), 0.1, 1e-12);
}