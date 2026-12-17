#include <gtest/gtest.h>
#include <cmath>
#include <sstream>
#include <string>
#include "StabilityAnalyzer.h"
#include "Model_1_2.h"
#include "Model_2_4.h"
#include "Model_3_6.h"

struct StabilityCase
{
    const char* name;
    double a;
    Stability expected;
};

class Linear12StabilityParamTest : public ::testing::TestWithParam<StabilityCase>
{
};

TEST_P(Linear12StabilityParamTest, ClassifiesCoefficient)
{
    const StabilityCase& p = GetParam();
    StabilityResult result = StabilityAnalyzer::analyzeLinear12(p.a);
    EXPECT_EQ(result.classification, p.expected) << p.name;
    EXPECT_DOUBLE_EQ(result.root, p.a);
    EXPECT_EQ(result.isAsymptoticallyStable(), p.expected == Stability::Stable);
}

INSTANTIATE_TEST_SUITE_P(
    Variant, Linear12StabilityParamTest,
    ::testing::Values(
        StabilityCase{"Zero",                 0.00, Stability::Stable},
        StabilityCase{"PositiveStable",       0.50, Stability::Stable},
        StabilityCase{"NegativeStable",      -0.50, Stability::Stable},
        StabilityCase{"AlmostUnit",           0.99, Stability::Stable},
        StabilityCase{"UnitBoundary",         1.00, Stability::Marginal},
        StabilityCase{"NegativeUnitBoundary",-1.00, Stability::Marginal},
        StabilityCase{"JustOutside",          1.01, Stability::Unstable},
        StabilityCase{"Unstable",             2.00, Stability::Unstable},
        StabilityCase{"NegativeUnstable",    -1.50, Stability::Unstable}
    ),
    [](const ::testing::TestParamInfo<StabilityCase>& info)
    {
        return info.param.name;
    }
);

// Проверка анализа модели 1.2 через коэффициенты
TEST(StabilityAnalyzerTest, AnalyzeModel12UsesCoefficients)
{
    Model_1_2 model(0.5, 1.0, 0);
    StabilityResult result = StabilityAnalyzer::analyze(model);
    EXPECT_EQ(result.classification, Stability::Stable);
    EXPECT_DOUBLE_EQ(result.root, 0.5);
}

// Проверка обнаружения неустойчивости модели 1.2
TEST(StabilityAnalyzerTest, AnalyzeModel12Unstable)
{
    Model_1_2 model(1.5, 1.0, 0);
    StabilityResult result = StabilityAnalyzer::analyze(model);
    EXPECT_EQ(result.classification, Stability::Unstable);
    EXPECT_DOUBLE_EQ(result.root, 1.5);
}

// Проверка линеаризации модели 2.4
TEST(StabilityAnalyzerTest, AnalyzeModel24UsesLinearization)
{
    Model_2_4 model(0.7, 1.0);
    StabilityResult result = StabilityAnalyzer::analyze(model);
    EXPECT_EQ(result.classification, Stability::Stable);
    EXPECT_DOUBLE_EQ(result.root, 0.7);
}

// Проверка полюса на единице для модели 3.6
TEST(StabilityAnalyzerTest, AnalyzeModel36PoleAtOne)
{
    Model_3_6 model(0.1, 1.0, 0.1);
    StabilityResult result = StabilityAnalyzer::analyze(model);
    EXPECT_EQ(result.classification, Stability::Marginal);
    EXPECT_DOUBLE_EQ(result.root, 1.0);
}

// Проверка отсутствия предупреждений для устойчивой системы
TEST(StabilityAnalyzerTest, WriteWarningSilentForStable)
{
    Model_1_2 model(0.5, 1.0, 0);
    std::ostringstream out;
    EXPECT_FALSE(StabilityAnalyzer::writeWarning(model, out));
    EXPECT_TRUE(out.str().empty());
}

// Проверка вывода предупреждения для неустойчивой системы
TEST(StabilityAnalyzerTest, WriteWarningForUnstable)
{
    Model_1_2 model(1.5, 1.0, 0);
    std::ostringstream out;
    EXPECT_TRUE(StabilityAnalyzer::writeWarning(model, out));
    EXPECT_NE(out.str().find("неустойчивый"), std::string::npos);
    EXPECT_NE(out.str().find("1.5"), std::string::npos);
}

// Проверка вывода предупреждения для границы устойчивости
TEST(StabilityAnalyzerTest, WriteWarningForMarginal)
{
    Model_1_2 model(1.0, 1.0, 0);
    std::ostringstream out;
    EXPECT_TRUE(StabilityAnalyzer::writeWarning(model, out));
    EXPECT_NE(out.str().find("границе"), std::string::npos);
}

// Проверка наличия ключевой информации в отчете
TEST(StabilityAnalyzerTest, FormatReportContainsKeyInfo)
{
    Model_1_2 model(0.5, 1.0, 0);
    std::string report = StabilityAnalyzer::formatReport(model);
    EXPECT_NE(report.find("Model_1_2"), std::string::npos);
    EXPECT_NE(report.find("Stable"), std::string::npos);
    EXPECT_NE(report.find("Уравнение"), std::string::npos);
}

// Проверка отображения неустойчивости в отчете
TEST(StabilityAnalyzerTest, FormatReportShowsUnstable)
{
    Model_1_2 model(2.0, 1.0, 0);
    std::string report = StabilityAnalyzer::formatReport(model);
    EXPECT_NE(report.find("Unstable"), std::string::npos);
}

// Проверка маппинга названий статусов
TEST(StabilityAnalyzerTest, StatusNameMapping)
{
    EXPECT_STREQ(StabilityAnalyzer::statusName(Stability::Stable), "Stable");
    EXPECT_STREQ(StabilityAnalyzer::statusName(Stability::Marginal), "Marginal");
    EXPECT_STREQ(StabilityAnalyzer::statusName(Stability::Unstable), "Unstable");
}

// Проверка обработки некорректных коэффициентов модели
TEST(StabilityAnalyzerTest, HandlesInvalidCoefficients)
{
    // Mock-модель, возвращающая пустой вектор коэффициентов
    class BadModel : public Model
    {
    public:
        double processStep(double) override { return 0.0; }
        void resetState() override {}
        std::string getName() const override { return "Bad"; }
        std::string getEquation() const override { return ""; }
        std::vector<double> characteristicCoefficients() const override 
        { 
            return {}; 
        }
        void setInitialState(const std::vector<double>&) override {}
        double getState() const override { return 0.0; }
    };
    
    BadModel bad;
    StabilityResult result = StabilityAnalyzer::analyze(bad);
    EXPECT_EQ(result.classification, Stability::Unstable);
}