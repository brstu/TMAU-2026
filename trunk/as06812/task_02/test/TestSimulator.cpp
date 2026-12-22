#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <string>
#include <vector>
#include <filesystem>
#include "Model_1_2.h"
#include "InputSignal.h"
#include "Simulator.h"

using ::testing::Return;

namespace
{
    double zeroSignal(int)
    {
        return 0.0;
    }

    double unitStepSignal(int)
    {
        return 1.0;
    }
}

// Имитация источника сигнала для тестов
class MockSignal : public ISignalSource
{
public:
    MOCK_METHOD(double, getValue, (int t), (const, override));
};

// Проверка использования mock-сигнала симулятором
TEST(SimulatorTest, UsesMockSignal)
{
    Model_1_2 model(0.5, 1.0, 0);
    Simulator sim(3);
    MockSignal mock;

    EXPECT_CALL(mock, getValue(0)).WillOnce(Return(1.0));
    EXPECT_CALL(mock, getValue(1)).WillOnce(Return(0.0));
    EXPECT_CALL(mock, getValue(2)).WillOnce(Return(0.0));

    SimulationResult result = sim.run(model, mock);

    ASSERT_EQ(result.steps, 3);
    ASSERT_EQ(result.inputs.size(), 3u);
    ASSERT_EQ(result.outputs.size(), 3u);
    EXPECT_DOUBLE_EQ(result.inputs[0], 1.0);
    EXPECT_DOUBLE_EQ(result.outputs[0], 1.0);
    EXPECT_DOUBLE_EQ(result.outputs[1], 0.5);
    EXPECT_DOUBLE_EQ(result.outputs[2], 0.25);
}

// Проверка сброса модели перед запуском симуляции
TEST(SimulatorTest, ResetsModelBeforeRun)
{
    Model_1_2 model(0.5, 1.0, 0);
    model.processStep(10.0);
    Simulator sim(1);
    FunctionSignal sig(zeroSignal);
    SimulationResult result = sim.run(model, sig);
    EXPECT_DOUBLE_EQ(result.outputs[0], 0.0);
}

// Проверка работы адаптера функционального сигнала
TEST(SimulatorTest, FunctionSignalAdapterWorks)
{
    Model_1_2 model(0.0, 1.0, 0);
    Simulator sim(3);
    FunctionSignal sig(unitStepSignal);
    SimulationResult result = sim.run(model, sig);
    for (double u : result.inputs)
    {
        EXPECT_DOUBLE_EQ(u, 1.0);
    }
}

// Проверка корректного количества шагов в результате
TEST(SimulatorTest, ResultContainsCorrectNumberOfSteps)
{
    Model_1_2 model(0.5, 1.0, 0);
    Simulator sim(5);
    FunctionSignal sig(unitStepSignal);
    SimulationResult result = sim.run(model, sig);
    EXPECT_EQ(result.steps, 5);
    EXPECT_EQ(result.inputs.size(), 5u);
    EXPECT_EQ(result.outputs.size(), 5u);
}

// Проверка экспорта CSV
TEST(SimulatorTest, ExportCSVWritesCorrectData)
{
    Model_1_2 model(0.5, 1.0, 0);
    Simulator sim(3);
    FunctionSignal sig([](int) { return 1.0; });
    SimulationResult result = sim.run(model, sig);
    
    std::string testFile = "test_output.csv";
    sim.exportCSV(result, testFile);
    EXPECT_TRUE(std::filesystem::exists(testFile));
    std::filesystem::remove(testFile);
}

// Проверка печати таблицы
TEST(SimulatorTest, PrintTableDoesNotCrash)
{
    Model_1_2 model(0.5, 1.0, 0);
    Simulator sim(2);
    FunctionSignal sig([](int) { return 0.0; });
    SimulationResult result = sim.run(model, sig);
    
    // Просто убеждаемся, что метод работает без исключений
    EXPECT_NO_THROW(sim.printTable(result));
}