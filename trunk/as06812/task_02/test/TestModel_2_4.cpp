#include <gtest/gtest.h>
#include <cmath>
#include <string>
#include <vector>

#include "Model_2_4.h"

struct Model24Case
{
    const char* name;
    double a;
    double b;
    double y0;
    double u;
    double expected;
};

class Model24ParamTest : public ::testing::TestWithParam<Model24Case>
{
};

// Проверка одного шага нелинейной модели
TEST_P(Model24ParamTest, SingleStep)
{
    const Model24Case& p = GetParam();
    Model_2_4 model(p.a, p.b);
    model.setInitialState({p.y0});
    EXPECT_NEAR(model.processStep(p.u), p.expected, 1e-12) << p.name;
}

INSTANTIATE_TEST_SUITE_P(
    Variant, Model24ParamTest,
    ::testing::Values(
        Model24Case{"AtRest", 0.8, 2.5, 0.0, 0.0, 0.0},
        Model24Case{"LinearTermOnly", 0.5, 0.0, 1.0, 0.0, 0.5 * std::cos(1.0)},
        Model24Case{"LogTermOnly", 0.0, 2.0, 0.0, std::exp(1.0) - 1.0, 2.0},
        Model24Case{"NegativeInputSymmetry", 0.0, 2.0, 0.0,
                    -(std::exp(1.0) - 1.0), 2.0}
    ),
    [](const ::testing::TestParamInfo<Model24Case>& info)
    {
        return info.param.name;
    }
);

// Проверка симметрии логарифмического члена
TEST(Model24Test, SymmetricLogTermInInput)
{
    Model_2_4 pos(0.0, 1.0);
    Model_2_4 neg(0.0, 1.0);
    EXPECT_DOUBLE_EQ(pos.processStep(2.0), neg.processStep(-2.0));
}

// Проверка очистки состояния нелинейной модели
TEST(Model24Test, ResetClearsState)
{
    Model_2_4 model(0.5, 1.0);
    model.processStep(1.0);
    EXPECT_NE(model.getState(), 0.0);
    model.resetState();
    EXPECT_DOUBLE_EQ(model.getState(), 0.0);
}

// Проверка линеаризации нелинейной модели
TEST(Model24Test, CharacteristicCoefficientsLinearization)
{
    Model_2_4 model(0.7, 1.0);
    std::vector<double> coeffs = model.characteristicCoefficients();
    ASSERT_EQ(coeffs.size(), 2u);
    EXPECT_DOUBLE_EQ(coeffs[0], -0.7);
    EXPECT_DOUBLE_EQ(coeffs[1], 1.0);
}

// Проверка состояния покоя при нулевых входах
TEST(Model24Test, ZeroInputZeroStateAtRest)
{
    Model_2_4 model(0.5, 1.0);
    EXPECT_DOUBLE_EQ(model.processStep(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.processStep(0.0), 0.0);
}

// Проверка геттеров коэффициентов
TEST(Model24Test, GettersReturnConstructorValues)
{
    Model_2_4 model(0.3, 2.5);
    EXPECT_DOUBLE_EQ(model.getA(), 0.3);
    EXPECT_DOUBLE_EQ(model.getB(), 2.5);
}

// Проверка непустоты имени и уравнения
TEST(Model24Test, NameAndEquationAreNotEmpty)
{
    Model_2_4 model(0.5, 1.0);
    EXPECT_EQ(model.getName(), "Model_2_4");
    EXPECT_FALSE(model.getEquation().empty());
}