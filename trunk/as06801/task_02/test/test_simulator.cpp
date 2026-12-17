// Тесты фабрики моделей, параметров и вывода результатов.
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "simulator.hpp"
#include "test_utils.hpp"

using ::testing::HasSubstr;

namespace {

// ------------------------------------------------ фабрика моделей

TEST(Factory, ListsAllThirtyModels) {
    const auto ids = allIds();
    EXPECT_EQ(ids.size(), 30u);
    EXPECT_EQ(std::count(ids.begin(), ids.end(), "1.1"), 1);
    EXPECT_EQ(std::count(ids.begin(), ids.end(), "2.3"), 1);
    EXPECT_EQ(std::count(ids.begin(), ids.end(), "3.5"), 1);
}

class FactoryById : public ::testing::TestWithParam<std::string> {};

TEST_P(FactoryById, CreatesModelWithMatchingId) {
    const auto model = makeModel(GetParam(), Params{});
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->id(), GetParam());
    EXPECT_FALSE(model->title().empty());
}

INSTANTIATE_TEST_SUITE_P(Variant1, FactoryById, ::testing::Values("1.1", "2.3", "3.5"));

TEST(Factory, UnknownIdReturnsNull) {
    EXPECT_EQ(makeModel("9.9", Params{}), nullptr);
    EXPECT_EQ(makeModel("", Params{}), nullptr);
}

TEST(Params, ReturnsStoredValueOrDefault) {
    Params p;
    p.v["a"] = 0.3;
    EXPECT_DOUBLE_EQ(p.get("a", 1.0), 0.3);
    EXPECT_DOUBLE_EQ(p.get("missing", 7.0), 7.0);
}

TEST(Factory, PassesParamsToModel) {
    Params p;
    p.v["a"] = 0.0;
    p.v["b"] = 3.0;
    const auto model = makeModel("1.1", p);
    ASSERT_NE(model, nullptr);
    const StepData data{{5.0}, {2.0}, 0};
    EXPECT_DOUBLE_EQ(model->nextStep(data.ctx()), 6.0);  // 0*5 + 3*2
}

// ------------------------------------------------ контекст шага

TEST(Context, ReturnsZeroBeforeSimulationStart) {
    const StepData data{{1.0, 2.0}, {3.0, 4.0}, 1};
    const Ctx c = data.ctx();
    EXPECT_DOUBLE_EQ(c.Y(0), 2.0);
    EXPECT_DOUBLE_EQ(c.Y(1), 1.0);
    EXPECT_DOUBLE_EQ(c.Y(2), 0.0);
    EXPECT_DOUBLE_EQ(c.U(0), 4.0);
    EXPECT_DOUBLE_EQ(c.U(5), 0.0);
}

// ------------------------------------------------ безопасность пути и csv

class UnsafePath : public ::testing::TestWithParam<std::string> {};

TEST_P(UnsafePath, IsRejected) { EXPECT_FALSE(isSafeCsvPath(GetParam())); }

INSTANTIATE_TEST_SUITE_P(Paths, UnsafePath, ::testing::Values("../out.csv", "dir/../../out.csv", "/tmp/out.csv"));

TEST(CsvPath, RelativePathIsAccepted) {
    EXPECT_TRUE(isSafeCsvPath("output/model_1.1_step.csv"));
    EXPECT_TRUE(isSafeCsvPath("out.csv"));
}

class CsvFile : public ::testing::Test {
protected:
    static constexpr const char* kPath = "test_tmp_output.csv";
    void TearDown() override { std::remove(kPath); }
};

TEST_F(CsvFile, SavesHeaderAndRows) {
    ASSERT_TRUE(saveCsv(kPath, {1.0, 0.0}, {0.0, 0.5}));
    std::ifstream in(kPath);
    std::string header;
    std::string row0;
    std::string row1;
    std::getline(in, header);
    std::getline(in, row0);
    std::getline(in, row1);
    EXPECT_EQ(header, "tau,u,y");
    EXPECT_EQ(row0, "0,1,0");
    EXPECT_EQ(row1, "1,0,0.5");
}

TEST_F(CsvFile, RejectsUnsafeAndUnwritablePaths) {
    EXPECT_FALSE(saveCsv("../test_tmp_output.csv", {1.0}, {0.0}));
    EXPECT_FALSE(saveCsv("no_such_dir/test_tmp_output.csv", {1.0}, {0.0}));
}

// ------------------------------------------------ таблица результатов

TEST(PrintTable, PrintsHeaderAndOneRowPerSample) {
    CoutCapture capture;
    printTable({1.0, 1.0, 1.0}, {0.0, 0.5, 0.9});
    const std::string text = capture.str();
    EXPECT_THAT(text, HasSubstr("tau"));
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 2 + 3);  // 2 строки шапки + 3 строки данных
}

// Все 30 моделей создаются и считаются со значениями по умолчанию без сбоев.
class AllModels : public ::testing::TestWithParam<std::string> {};

TEST_P(AllModels, SimulateWithDefaultParameters) {
    const auto model = makeModel(GetParam(), Params{});
    ASSERT_NE(model, nullptr);
    const std::string id = GetParam();
    std::string info;
    const bool stable = model->isStable(info);
    EXPECT_FALSE(info.empty());
    if (id.rfind("1.", 0) == 0) {
        EXPECT_TRUE(stable) << "коэффициенты по умолчанию должны быть устойчивыми";
    }

    CoutCapture capture;  // simulate() может сообщить о расходимости
    const auto y = simulate(*model, makeInput(Input::Step, 20, 1.0), 0.0, 20);
    ASSERT_FALSE(y.empty());
    for (double value : y) EXPECT_TRUE(std::isfinite(value)) << "модель " << id;
}

INSTANTIATE_TEST_SUITE_P(Factory, AllModels, ::testing::ValuesIn(allIds()));

}  // namespace
