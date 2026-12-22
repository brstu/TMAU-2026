#include <gtest/gtest.h>
#include <cmath>

#include "InputSignal.h"

// Проверка ступенчатого сигнала
TEST(SignalTest, StepReturnsConstantAmplitude)
{
    InputSignal s(InputSignal::Type::STEP, 2.5);
    EXPECT_DOUBLE_EQ(s.getValue(0), 2.5);
    EXPECT_DOUBLE_EQ(s.getValue(1), 2.5);
    EXPECT_DOUBLE_EQ(s.getValue(100), 2.5);
}

TEST(SignalTest, StepDefaultAmplitudeIsOne)
{
    InputSignal s(InputSignal::Type::STEP);
    EXPECT_DOUBLE_EQ(s.getValue(5), 1.0);
}

// Проверка импульсного сигнала
TEST(SignalTest, ImpulseFiresOnlyAtZero)
{
    InputSignal s(InputSignal::Type::IMPULSE, 1.5);
    EXPECT_DOUBLE_EQ(s.getValue(0), 1.5);
    int times[] = {1, 2, 5, 100};
    for (int t : times)
    {
        EXPECT_DOUBLE_EQ(s.getValue(t), 0.0);
    }
}

// Проверка гармонического сигнала
TEST(SignalTest, HarmonicMatchesSine)
{
    InputSignal s(InputSignal::Type::HARMONIC, 2.0);
    int times[] = {0, 1, 2, 3};
    for (int t : times)
    {
        EXPECT_NEAR(s.getValue(t), 2.0 * std::sin(static_cast<double>(t)), 1e-12)
            << "t = " << t;
    }
}

TEST(SignalTest, HarmonicAtPiOverTwo)
{
    const double pi = std::acos(-1.0);
    InputSignal s(InputSignal::Type::HARMONIC, 1.0);
    int t_half = static_cast<int>(pi / 2.0);
    EXPECT_NEAR(s.getValue(t_half), std::sin(static_cast<double>(t_half)), 1e-12);
}

// Покрытие метода toString()
TEST(SignalTest, ToStringReturnsCorrectNames)
{
    EXPECT_EQ(InputSignal(InputSignal::Type::STEP).toString(), "Step");
    EXPECT_EQ(InputSignal(InputSignal::Type::IMPULSE).toString(), "Impulse");
    EXPECT_EQ(InputSignal(InputSignal::Type::HARMONIC).toString(), "Harmonic");
}

// Покрытие геттеров getType() и getAmplitude()
TEST(SignalTest, GettersReturnExpectedValues)
{
    InputSignal s(InputSignal::Type::HARMONIC, 2.5);
    EXPECT_EQ(s.getType(), InputSignal::Type::HARMONIC);
    EXPECT_DOUBLE_EQ(s.getAmplitude(), 2.5);
}

namespace
{
    double constantThree(int)
    {
        return 3.0;
    }

    double sumTimesTwo(int t)
    {
        return static_cast<double>(t) * 2.0;
    }
}

// Покрытие адаптера FunctionSignal
TEST(FunctionSignalTest, WrapsConstantFunction)
{
    FunctionSignal s(constantThree);
    EXPECT_DOUBLE_EQ(s.getValue(0), 3.0);
    EXPECT_DOUBLE_EQ(s.getValue(5), 3.0);
}

TEST(FunctionSignalTest, WrapsArithmeticFunction)
{
    FunctionSignal s(sumTimesTwo);
    EXPECT_DOUBLE_EQ(s.getValue(0), 0.0);
    EXPECT_DOUBLE_EQ(s.getValue(3), 6.0);
    EXPECT_DOUBLE_EQ(s.getValue(10), 20.0);
}