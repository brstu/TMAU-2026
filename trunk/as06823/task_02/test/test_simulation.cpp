#include "Simulation.h"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

// ============================================================
// Parameterized signal simulation
// ============================================================

struct SimulationCase {
    InputSignal signal;
    std::vector<double> expectedOutputs;
};

class SimulationParameterizedTest
    : public ::testing::TestWithParam<SimulationCase> {};

TEST_P(
    SimulationParameterizedTest,
    CalculatesExpectedSequenceForInputSignal
) {
    constexpr double dt = 0.1;

    Model310 model(1.0, 0.2);

    const SimulationCase& testCase = GetParam();

    const auto result = simulate(
        model,
        testCase.signal,
        static_cast<int>(testCase.expectedOutputs.size()),
        dt
    );

    ASSERT_EQ(result.size(), testCase.expectedOutputs.size());

    for (std::size_t i = 0; i < result.size(); ++i) {
        EXPECT_NEAR(
            result[i].output,
            testCase.expectedOutputs[i],
            1e-10
        ) << "Ошибка на шаге " << i;

        EXPECT_NEAR(
            result[i].time,
            (i + 1) * dt,
            1e-12
        );
    }
}

INSTANTIATE_TEST_SUITE_P(
    StepImpulseAndHarmonic,
    SimulationParameterizedTest,
    ::testing::Values(
        SimulationCase{
            InputSignal::Step,
            {0.12, 0.228, 0.3252}
        },
        SimulationCase{
            InputSignal::Impulse,
            {0.12, 0.128, 0.1352}
        },
        SimulationCase{
            InputSignal::Harmonic,
            {0.02, 0.12214709848079, 0.22086213131527}
        }
    )
);

// ============================================================
// Injected input function
// ============================================================

TEST(
    SimulationTest,
    InjectedInputFunctionCanReplaceStandardSignal
) {
    Model310 model(1.0, 0.0);

    const std::vector<double> injectedValues = {
        0.0, 2.0, -2.0
    };

    const auto result = simulate(
        model,
        3,
        0.1,
        [&injectedValues](int tau) {
            return injectedValues.at(
                static_cast<std::size_t>(tau)
            );
        }
    );

    ASSERT_EQ(result.size(), 3U);

    EXPECT_DOUBLE_EQ(result[0].input, 0.0);
    EXPECT_DOUBLE_EQ(result[1].input, 2.0);
    EXPECT_DOUBLE_EQ(result[2].input, -2.0);
}

TEST(
    SimulationTest,
    InputFunctionReceivesCorrectIndexes
) {
    Model310 model(0.0, 0.0);

    std::vector<int> receivedIndexes;

    const auto result = simulate(
        model,
        4,
        0.1,
        [&receivedIndexes](int tau) {
            receivedIndexes.push_back(tau);
            return 1.0;
        }
    );

    ASSERT_EQ(result.size(), 4U);

    EXPECT_EQ(receivedIndexes, (std::vector<int>{0, 1, 2, 3}));
}

TEST(
    SimulationTest,
    RecordsAllSimulationPointFieldsCorrectly
) {
    Model310 model(1.0, 0.2);

    const std::vector<double> inputs = {1.0, 2.0};

    const auto result = simulate(
        model,
        2,
        0.1,
        [&inputs](int tau) {
            return inputs.at(static_cast<std::size_t>(tau));
        }
    );

    ASSERT_EQ(result.size(), 2U);

    EXPECT_EQ(result[0].tau, 0);
    EXPECT_EQ(result[0].step, 1);
    EXPECT_NEAR(result[0].time, 0.1, 1e-12);
    EXPECT_DOUBLE_EQ(result[0].input, 1.0);
    EXPECT_NEAR(result[0].output, 0.12, 1e-12);

    EXPECT_EQ(result[1].tau, 1);
    EXPECT_EQ(result[1].step, 2);
    EXPECT_NEAR(result[1].time, 0.2, 1e-12);
    EXPECT_DOUBLE_EQ(result[1].input, 2.0);
    EXPECT_NEAR(result[1].output, 0.328, 1e-12);
}

// ============================================================
// Number of steps
// ============================================================

TEST(SimulationTest, RejectsZeroSteps) {
    Model16 model(0.4, 0.2, 0.1, 0.5);

    EXPECT_THROW(
        simulate(model, InputSignal::Step, 0, 0.1),
        std::invalid_argument
    );
}

TEST(SimulationTest, RejectsNegativeSteps) {
    Model16 model(0.4, 0.2, 0.1, 0.5);

    EXPECT_THROW(
        simulate(model, InputSignal::Step, -1, 0.1),
        std::invalid_argument
    );
}

TEST(SimulationTest, RejectsMoreThanMaximumSteps) {
    Model16 model(0.4, 0.2, 0.1, 0.5);

    EXPECT_THROW(
        simulate(model, InputSignal::Step, 100001, 0.1),
        std::invalid_argument
    );
}

TEST(SimulationTest, AcceptsOneStep) {
    Model310 model(1.0, 0.2);

    const auto result = simulate(
        model,
        InputSignal::Step,
        1,
        0.1
    );

    ASSERT_EQ(result.size(), 1U);
    EXPECT_NEAR(result[0].output, 0.12, 1e-12);
}

TEST(SimulationTest, AcceptsMaximumNumberOfSteps) {
    Model310 model(0.0, 0.0);

    const auto result = simulate(
        model,
        InputSignal::Impulse,
        100000,
        0.1
    );

    EXPECT_EQ(result.size(), 100000U);
}

// ============================================================
// Time step validation
// ============================================================

TEST(SimulationTest, RejectsInvalidTimeSteps) {
    Model310 model(1.0, 0.2);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    const std::array<double, 5> invalidSteps = {
        nan,
        inf,
        -inf,
        0.0,
        -0.1
    };

    for (double dt : invalidSteps) {
        EXPECT_THROW(
            simulate(model, InputSignal::Step, 1, dt),
            std::invalid_argument
        );
    }
}

// ============================================================
// Input function validation
// ============================================================

TEST(SimulationTest, RejectsEmptyInputFunction) {
    Model310 model(1.0, 0.2);

    const InputFunction emptyFunction;

    EXPECT_THROW(
        simulate(model, 1, 0.1, emptyFunction),
        std::invalid_argument
    );
}

TEST(SimulationTest, RejectsNonFiniteInputFromFunction) {
    Model310 model(1.0, 0.2);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        simulate(
            model,
            1,
            0.1,
            [nan](int) {
                return nan;
            }
        ),
        ModelCalculationError
    );

    EXPECT_THROW(
        simulate(
            model,
            1,
            0.1,
            [inf](int) {
                return inf;
            }
        ),
        ModelCalculationError
    );
}

TEST(SimulationTest, PropagatesInputFunctionException) {
    Model310 model(1.0, 0.2);

    EXPECT_THROW(
        simulate(
            model,
            1,
            0.1,
            [](int) -> double {
                throw std::runtime_error("Input function error");
            }
        ),
        std::runtime_error
    );
}

TEST(SimulationTest, ResetsModelBeforeCallingInputFunction) {
    Model310 model(1.0, 0.2);

    model.advance(1.0, 0.1);

    ASSERT_NE(model.value(), 0.0);

    EXPECT_THROW(
        simulate(
            model,
            1,
            0.1,
            [](int) -> double {
                throw std::runtime_error("Test exception");
            }
        ),
        std::runtime_error
    );

    EXPECT_DOUBLE_EQ(model.value(), 0.0);
}

TEST(SimulationTest, RejectsUnknownSignal) {
    Model310 model(1.0, 0.2);

    const auto invalidSignal = static_cast<InputSignal>(999);

    EXPECT_THROW(
        simulate(model, invalidSignal, 1, 0.1),
        std::invalid_argument
    );
}

// ============================================================
// Simulation reset
// ============================================================

TEST(SimulationTest, ResetsModelBeforeNewSimulation) {
    Model310 model(1.0, 0.2);

    model.advance(1.0, 0.1);

    ASSERT_NE(model.value(), 0.0);

    const auto result = simulate(
        model,
        InputSignal::Step,
        1,
        0.1
    );

    ASSERT_EQ(result.size(), 1U);

    EXPECT_NEAR(result[0].output, 0.12, 1e-12);
}

// ============================================================
// Euler method accuracy
// ============================================================

TEST(
    SimulationTest,
    EulerErrorDecreasesWhenTimeStepIsReduced
) {
    constexpr double finalTime = 1.0;
    constexpr double a = 1.0;
    constexpr double b = 0.2;
    constexpr double input = 1.0;

    const double exact =
        (b + input) / a *
        (1.0 - std::exp(-a * finalTime));

    Model310 coarseModel(a, b);
    Model310 fineModel(a, b);

    const auto coarse = simulate(
        coarseModel,
        10,
        0.1,
        [input](int) {
            return input;
        }
    );

    const auto fine = simulate(
        fineModel,
        100,
        0.01,
        [input](int) {
            return input;
        }
    );

    ASSERT_FALSE(coarse.empty());
    ASSERT_FALSE(fine.empty());

    const double coarseError =
        std::abs(coarse.back().output - exact);

    const double fineError =
        std::abs(fine.back().output - exact);

    EXPECT_LT(fineError, coarseError);
}