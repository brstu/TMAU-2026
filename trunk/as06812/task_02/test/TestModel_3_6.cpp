#include <gtest/gtest.h>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "Model_3_6.h"

struct Model36Case
{
    const char* name;
    double a;
    double b;
    double dt;
    double y0;
    double u;
    double expected;
};

class Model36ParamTest : public ::testing::TestWithParam<Model36Case>
{
};

// Проверка одного шага метода Эйлера
TEST_P(Model36ParamTest, SingleEulerStep)
{
    const Model36Case& p = GetParam();
    Model_3_6 model(p.a, p.b, p.dt);
    model.setInitialState({p.y0});
    EXPECT_NEAR(model.processStep(p.u), p.expected, 1e-12) << p.name;
}

INSTANTIATE_TEST_SUITE_P(
    Variant, Model36ParamTest,
    ::testing::Values(
        Model36Case{"ZeroState", 0.0, 1.0, 0.1, 0.0, 1.0, 0.1},
        Model36Case{"CubicTerm", 1.0, 0.0, 0.1, 1.0, 0.0, 1.1},
        Model36Case{"RestState", 5.0, 5.0, 0.1, 0.0, 0.0, 0.0}
    ),
    [](const ::testing::TestParamInfo<Model36Case>& info)
    {
        return info.param.name;
    }
);

// Проверка последовательных шагов метода Эйлера
TEST(Model36Test, SequentialEulerSteps)
{
    Model_3_6 model(0.0, 1.0, 0.1);
    EXPECT_NEAR(model.processStep(1.0), 0.1, 1e-12);
    EXPECT_NEAR(model.processStep(1.0), 0.2, 1e-12);
    EXPECT_NEAR(model.processStep(1.0), 0.3, 1e-12);
}

// Проверка очистки состояния дифференциальной модели
TEST(Model36Test, ResetClearsState)
{
    Model_3_6 model(0.5, 1.0, 0.1);
    model.processStep(1.0);
    EXPECT_NE(model.getState(), 0.0);
    model.resetState();
    EXPECT_DOUBLE_EQ(model.getState(), 0.0);
}

// Проверка полюса на единице для дифференциальной модели
TEST(Model36Test, CharacteristicCoefficientsPoleAtOne)
{
    Model_3_6 model(0.1, 1.0, 0.1);
    std::vector<double> coeffs = model.characteristicCoefficients();
    ASSERT_EQ(coeffs.size(), 2u);
    EXPECT_DOUBLE_EQ(coeffs[0], -1.0);
    EXPECT_DOUBLE_EQ(coeffs[1], 1.0);
}

// Проверка сходимости метода Эйлера к аналитическому решению
TEST(Model36Test, EulerConvergenceMatchesAnalyticalSolution)
{
    // dy/dt = -1.0 * y^3
    // Аналитическое решение: y(t) = y0 / sqrt(2 * t * y0^2 + 1)
    const double a = -1.0;
    const double b = 0.0;
    const double y0 = 2.0;
    const double targetTime = 1.0;

    std::function<double(int)> calculateError = [a, b, y0, targetTime](int steps) -> double
    {
        double dt = targetTime / static_cast<double>(steps);
        Model_3_6 model(a, b, dt);
        model.setInitialState({y0});

        for (int i = 0; i < steps; ++i)
        {
            model.processStep(0.0);
        }

        double numericalY = model.getState();
        double analyticalY = y0 / std::sqrt(2.0 * targetTime * y0 * y0 + 1.0);

        return std::abs(numericalY - analyticalY);
    };

    const int baseSteps = 100;
    double error1 = calculateError(baseSteps);
    double error2 = calculateError(baseSteps * 2);

    double ratio = error1 / error2;
    EXPECT_NEAR(ratio, 2.0, 0.4) << "euler method does not show 1st order convergence";
}

// Проверка состояния покоя при нулевых входах
TEST(Model36Test, ZeroInputZeroStateAtRest)
{
    Model_3_6 model(0.5, 1.0, 0.1);
    EXPECT_DOUBLE_EQ(model.processStep(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.processStep(0.0), 0.0);
}

// Проверка геттеров коэффициентов
TEST(Model36Test, GettersReturnConstructorValues)
{
    Model_3_6 model(0.3, 2.5, 0.05);
    EXPECT_DOUBLE_EQ(model.getA(), 0.3);
    EXPECT_DOUBLE_EQ(model.getB(), 2.5);
    EXPECT_DOUBLE_EQ(model.getDt(), 0.05);
}

// Проверка непустоты имени и уравнения
TEST(Model36Test, NameAndEquationAreNotEmpty)
{
    Model_3_6 model(0.5, 1.0, 0.1);
    EXPECT_EQ(model.getName(), "Model_3_6");
    EXPECT_FALSE(model.getEquation().empty());
}