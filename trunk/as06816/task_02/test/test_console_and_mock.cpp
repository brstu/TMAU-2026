#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <sstream>
#include <cstdio>
#include "ConsoleInput.h"
#include "InputProvider.h"
#include "Simulation.h"
#include "DiscreteIntegrator.h"

using ::testing::Return;

TEST(ConsoleInput, AcceptsIntegerInRange) {
    std::istringstream input("14\n"); std::ostringstream output; int value = 0;
    EXPECT_TRUE(readIntValue(input, output, "", 0, 20, value));
    EXPECT_EQ(value, 14);
}
TEST(ConsoleInput, RejectsOutOfRangeInteger) {
    std::istringstream input("99\n"); std::ostringstream output; int value = 0;
    EXPECT_FALSE(readIntValue(input, output, "", 0, 20, value));
    EXPECT_NE(output.str().find("Введите целое число"), std::string::npos);
}
TEST(ConsoleInput, UsesDefaultForEmptyDouble) {
    std::istringstream input("\n"); std::ostringstream output; double value = 0;
    EXPECT_TRUE(readDoubleValue(input, output, "", 0.6, false, value));
    EXPECT_DOUBLE_EQ(value, 0.6);
}
TEST(ConsoleInput, RejectsNanAndNonPositiveWhenRequired) {
    std::istringstream input("nan\n"); std::ostringstream output; double value = 0;
    EXPECT_FALSE(readDoubleValue(input, output, "", 0.1, true, value));
}

class MockInputProvider : public InputProvider {
public:
    MOCK_METHOD(double, valueAt, (int step), (override));
};

TEST(GoogleMock, SimulationRequestsInputForEachStepInOrder) {
    DiscreteIntegrator model(0.6, 1.0);
    MockInputProvider input;
    EXPECT_CALL(input, valueAt(0)).WillOnce(Return(1.0));
    EXPECT_CALL(input, valueAt(1)).WillOnce(Return(0.0));
    EXPECT_CALL(input, valueAt(2)).WillOnce(Return(0.0));
    EXPECT_TRUE(simulate(model, input, 2, "mock_input_test.csv"));
    EXPECT_NEAR(model.output(), -0.4, 1e-12);
    std::remove("mock_input_test.csv");
}
