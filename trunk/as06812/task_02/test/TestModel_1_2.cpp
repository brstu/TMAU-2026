#include <gtest/gtest.h>
#include <string>
#include <vector>

#include "Model_1_2.h"

struct Model12Case
{
    const char* name;
    double a;
    double b;
    int k;
    std::vector<double> inputs;
    std::vector<double> expected;
};

class Model12ParamTest : public ::testing::TestWithParam<Model12Case>
{
};

// Проверка последовательности шагов модели
TEST_P(Model12ParamTest, StepSequenceMatchesManual)
{
    const Model12Case& p = GetParam();
    Model_1_2 model(p.a, p.b, p.k);
    ASSERT_EQ(p.inputs.size(), p.expected.size());
    for (std::size_t i = 0; i < p.inputs.size(); ++i)
    {
        EXPECT_NEAR(model.processStep(p.inputs[i]), p.expected[i], 1e-9)
            << "step " << i << " in case '" << p.name << "'";
    }
}

INSTANTIATE_TEST_SUITE_P(
    Variant, Model12ParamTest,
    ::testing::Values(
        Model12Case{"NoDelayStep", 0.5, 1.0, 0,
                    {1, 1, 1, 1}, {1.0, 1.5, 1.75, 1.875}},
        Model12Case{"Delay2Step", 0.5, 1.0, 2,
                    {1, 1, 1, 1, 1}, {0.0, 0.0, 1.0, 1.5, 1.75}},
        Model12Case{"ZeroInput", 0.9, 1.0, 0,
                    {0, 0, 0}, {0.0, 0.0, 0.0}},
        Model12Case{"NegativeA", -0.5, 1.0, 0,
                    {1, 1, 1}, {1.0, 0.5, 0.75}}
    ),
    [](const ::testing::TestParamInfo<Model12Case>& info)
    {
        return info.param.name;
    }
);

// Проверка состояния покоя при нулевом входе
TEST(Model12Test, ZeroInputZeroStateAtRest)
{
    Model_1_2 model(0.5, 1.0, 0);
    for (int i = 0; i < 5; ++i)
    {
        EXPECT_DOUBLE_EQ(model.processStep(0.0), 0.0);
    }
}

// Проверка очистки состояния и очереди
TEST(Model12Test, ResetClearsStateAndQueue)
{
    Model_1_2 model(0.5, 1.0, 0);
    model.processStep(1.0);
    EXPECT_NE(model.getState(), 0.0);
    model.resetState();
    EXPECT_DOUBLE_EQ(model.getState(), 0.0);
    EXPECT_DOUBLE_EQ(model.processStep(1.0), 1.0);
}

// Проверка соответствия коэффициентов формуле
TEST(Model12Test, CharacteristicCoefficientsMatchFormula)
{
    Model_1_2 model(0.5, 1.0, 0);
    std::vector<double> coeffs = model.characteristicCoefficients();
    ASSERT_EQ(coeffs.size(), 2u);
    EXPECT_DOUBLE_EQ(coeffs[0], -0.5);
    EXPECT_DOUBLE_EQ(coeffs[1], 1.0);
}

// Проверка непустоты имени и уравнения
TEST(Model12Test, NameAndEquationAreNotEmpty)
{
    Model_1_2 model(0.5, 1.0, 2);
    EXPECT_EQ(model.getName(), "Model_1_2");
    EXPECT_FALSE(model.getEquation().empty());
}

// Проверка геттеров коэффициентов
TEST(Model12Test, GettersReturnConstructorValues)
{
    Model_1_2 model(0.3, 2.5, 4);
    EXPECT_DOUBLE_EQ(model.getA(), 0.3);
    EXPECT_DOUBLE_EQ(model.getB(), 2.5);
    EXPECT_EQ(model.getK(), 4);
}