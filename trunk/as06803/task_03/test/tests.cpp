#include "Simulation.h"
#include <gtest/gtest.h>
#include <stdexcept>

TEST(Models, LinearHistory) {
    EXPECT_DOUBLE_EQ(plant(1).nextStep(2, 3, 4, 5, 0.1), 3.3);
}
TEST(Models, NonlinearNegativeInput) {
    EXPECT_NEAR(plant(2).nextStep(1, 0, -2, 0, 0.1), 0.8*std::tanh(1.)-1.6, 1e-12);
}
TEST(Models, Euler) {
    EXPECT_DOUBLE_EQ(plant(3).nextStep(10, 0, 4, 0, 0.5), 11);
}
TEST(Models, InvalidChoice) {
    EXPECT_THROW(plant(4), std::invalid_argument);
    EXPECT_THROW(defaults(0), std::invalid_argument);
}
TEST(Controller, FirstDerivativeIsZero) {
    PID pid({2,1,3}, 0.5, 100);
    EXPECT_DOUBLE_EQ(pid.update(4), 10);
    EXPECT_DOUBLE_EQ(pid.update(2), -5);
}
TEST(Controller, SaturationBothSigns) {
    PID pid({10,0,0}, 1, 5);
    EXPECT_EQ(pid.update(3), 5);
    EXPECT_EQ(pid.update(-3), -5);
}
TEST(Controller, IntegralBound) {
    PID pid({0,1,0}, 1, 5);
    for (int k=0; k<100; ++k) pid.update(10);
    EXPECT_EQ(pid.update(-1), 4);
}
TEST(Controller, InvalidParameters) {
    EXPECT_THROW(PID({}, 0, 10), std::invalid_argument);
    EXPECT_THROW(PID({}, 1, -1), std::invalid_argument);
}
TEST(Simulation, FixedAtTarget) {
    auto s = defaults(3);
    s.initial = s.target;
    s.steps = 7;
    const auto rows = simulate(plant(3), s);
    ASSERT_EQ(rows.size(), 7u);
    EXPECT_DOUBLE_EQ(rows.back().time, 0.6);
    EXPECT_EQ(rows.back().next, s.target);
}
TEST(Simulation, InitialTolerance) {
    auto s = defaults(1);
    s.mode = Mode::Tolerance;
    s.initial = s.target + 0.05;
    EXPECT_TRUE(simulate(plant(1), s).empty());
}
TEST(Simulation, UnreachableTarget) {
    auto s = defaults(2);
    s.mode = Mode::Tolerance;
    s.target = 200;
    EXPECT_EQ(simulate(plant(2), s).size(), 200u);
}
TEST(Simulation, InvalidSettings) {
    auto s = defaults(1);
    s.steps = 0;
    EXPECT_THROW(simulate(plant(1), s), std::invalid_argument);
    s.steps = 1;
    s.epsilon = -1;
    EXPECT_THROW(simulate(plant(1), s), std::invalid_argument);
}
TEST(Simulation, FirstEntryVersusOvershoot) {
    auto s = defaults(3);
    s.mode = Mode::Tolerance;
    const auto rows = simulate(plant(3), s);
    ASSERT_EQ(rows.size(), 28u);
    EXPECT_LE(std::abs(rows.back().next-s.target), s.epsilon);
    EXPECT_GT(std::abs(rows.back().error), s.epsilon);
}
TEST(Simulation, NineExperiments) {
    for (int id : {1,2,3}) {
        auto s = defaults(id);
        s.steps = 1000;
        for (int w : {30,50,80}) {
            s.target = w;
            const auto rows = simulate(plant(id), s);
            ASSERT_EQ(rows.size(), 1000u);
            for (const auto& r : rows) EXPECT_LE(std::abs(r.u), s.limit);
            EXPECT_NEAR(rows.back().next, w, 0.01);
        }
    }
}
