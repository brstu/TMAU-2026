#include "InputSignals.h"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <string>
#include <tuple>

using SignalValueCase = std::tuple<InputSignal, int, double>;

class InputSignalValueTest
    : public ::testing::TestWithParam<SignalValueCase> {};

TEST_P(InputSignalValueTest, ReturnsExpectedValue) {
    const auto [signal, tau, expected] = GetParam();

    EXPECT_NEAR(
        inputValue(signal, tau),
        expected,
        1e-12
    );
}

INSTANTIATE_TEST_SUITE_P(
    AllSignalTypes,
    InputSignalValueTest,
    ::testing::Values(
        std::make_tuple(InputSignal::Step, 0, 1.0),
        std::make_tuple(InputSignal::Step, 5, 1.0),

        std::make_tuple(InputSignal::Impulse, 0, 1.0),
        std::make_tuple(InputSignal::Impulse, 1, 0.0),
        std::make_tuple(InputSignal::Impulse, 10, 0.0),

        std::make_tuple(InputSignal::Harmonic, 0, std::sin(0.0)),
        std::make_tuple(InputSignal::Harmonic, 1, std::sin(1.0)),
        std::make_tuple(InputSignal::Harmonic, 5, std::sin(5.0))
    )
);

// ============================================================
// Signal identifiers and names
// ============================================================

struct SignalMetadataCase {
    InputSignal signal;
    std::string expectedId;
    std::string expectedName;
};

class SignalMetadataTest
    : public ::testing::TestWithParam<SignalMetadataCase> {};

TEST_P(SignalMetadataTest, ReturnsCorrectIdentifierAndName) {
    const SignalMetadataCase& testCase = GetParam();

    EXPECT_EQ(
        std::string(signalId(testCase.signal)),
        testCase.expectedId
    );

    EXPECT_EQ(
        std::string(signalName(testCase.signal)),
        testCase.expectedName
    );
}

INSTANTIATE_TEST_SUITE_P(
    AllSignalTypes,
    SignalMetadataTest,
    ::testing::Values(
        SignalMetadataCase{
            InputSignal::Step,
            "step",
            "Ступенчатое"
        },
        SignalMetadataCase{
            InputSignal::Impulse,
            "impulse",
            "Импульсное"
        },
        SignalMetadataCase{
            InputSignal::Harmonic,
            "harmonic",
            "Гармоническое"
        }
    )
);

// ============================================================
// Invalid indexes
// ============================================================

TEST(InputSignalTest, RejectsNegativeIndex) {
    EXPECT_THROW(
        inputValue(InputSignal::Step, -1),
        std::invalid_argument
    );
}

TEST(InputSignalTest, RejectsNegativeIndexForEverySignal) {
    const InputSignal signals[] = {
        InputSignal::Step,
        InputSignal::Impulse,
        InputSignal::Harmonic
    };

    for (InputSignal signal : signals) {
        EXPECT_THROW(
            inputValue(signal, -10),
            std::invalid_argument
        );
    }
}

// ============================================================
// Invalid signal enum values
// ============================================================

TEST(InputSignalTest, RejectsUnknownSignalInInputValue) {
    const auto invalidSignal = static_cast<InputSignal>(999);

    EXPECT_THROW(
        inputValue(invalidSignal, 0),
        std::invalid_argument
    );
}

TEST(InputSignalTest, RejectsUnknownSignalInSignalId) {
    const auto invalidSignal = static_cast<InputSignal>(999);

    EXPECT_THROW(
        signalId(invalidSignal),
        std::invalid_argument
    );
}

TEST(InputSignalTest, RejectsUnknownSignalInSignalName) {
    const auto invalidSignal = static_cast<InputSignal>(999);

    EXPECT_THROW(
        signalName(invalidSignal),
        std::invalid_argument
    );
}