#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <string>

#include "LoopSimulator.h"
#include "PidRegulator.h"
#include "Plant.h"
#include "PlantModels.h"

// Проверка последовательности шагов модели с задержкой
TEST(PlantTest, Model12DelaySequence)
{
    Model12Plant plant(0.5, 1.0, 2);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 0.0);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 0.0);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 1.0);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 1.5);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 1.75);
}

// Проверка сброса состояния модели
TEST(PlantTest, ResetClearsState)
{
    Model12Plant plant(0.5, 1.0, 0);
    plant.processStep(1.0);
    EXPECT_NE(plant.getState(), 0.0);
    plant.resetState();
    EXPECT_DOUBLE_EQ(plant.getState(), 0.0);
}

// Проверка симметрии логарифмического члена по знаку входа
TEST(PlantTest, Model24SymmetricInput)
{
    Model24Plant positive(0.0, 1.0);
    Model24Plant negative(0.0, 1.0);
    EXPECT_DOUBLE_EQ(positive.processStep(2.0), negative.processStep(-2.0));
}

// Проверка шагов метода Эйлера дифференциальной модели
TEST(PlantTest, Model36EulerSteps)
{
    Model36Plant plant(0.0, 1.0, 0.1);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 0.1);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 0.2);
    EXPECT_DOUBLE_EQ(plant.processStep(1.0), 0.3);
}

// Проверка имён объектов, создаваемых фабрикой
TEST(PlantTest, FactoryCreatesNamedPlants)
{
    std::unique_ptr<IPlant> first = PlantFactory::create(PlantKind::Model12, 0.5, 1.0, 0.0);
    std::unique_ptr<IPlant> second = PlantFactory::create(PlantKind::Model24, 0.5, 1.0, 0.0);
    std::unique_ptr<IPlant> third = PlantFactory::create(PlantKind::Model36, 0.5, 1.0, 0.1);
    EXPECT_EQ(first->getName(), "Model_1_2");
    EXPECT_EQ(second->getName(), "Model_2_4");
    EXPECT_EQ(third->getName(), "Model_3_6");
}

// Проверка пропорционального канала регулятора
TEST(PidRegulatorTest, ProportionalTermOnly)
{
    PidGains gains;
    gains.kp = 2.0;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 2.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 2.0);
}

// Проверка накопления интегрального канала
TEST(PidRegulatorTest, IntegralTermAccumulates)
{
    PidGains gains;
    gains.ki = 1.0;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 2.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 3.0);
}

// Проверка дифференциального канала на постоянной ошибке
TEST(PidRegulatorTest, DerivativeTermDecays)
{
    PidGains gains;
    gains.kd = 1.0;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 0.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 0.0);
}

// Проверка ограничения выхода пределами актуатора
TEST(PidRegulatorTest, OutputClampedByLimits)
{
    PidGains gains;
    gains.kp = 10.0;
    gains.ki = 10.0;
    ControlLimits limits;
    limits.min = -1.0;
    limits.max = 1.0;
    PidRegulator regulator(gains, 1.0, limits);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(regulator.compute(1.0, 5.0), -1.0);
}

// Проверка сброса состояния регулятора
TEST(PidRegulatorTest, ResetClearsControl)
{
    PidGains gains;
    gains.kp = 2.0;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    regulator.compute(1.0, 0.0);
    EXPECT_NE(regulator.getLastControl(), 0.0);
    regulator.reset();
    EXPECT_DOUBLE_EQ(regulator.getLastControl(), 0.0);
}

// Проверка первой записи журнала цикла регулирования
TEST(LoopSimulatorTest, FirstRecordMatchesManual)
{
    Model12Plant plant(0.0, 1.0, 0);
    PidGains gains;
    gains.kp = 1.0;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    LoopSimulator simulator;
    LoopConfig config;
    config.steps = 3;

    LoopResult result = simulator.run(plant, regulator, 1.0, config);
    ASSERT_EQ(result.records.size(), 3u);
    const StepRecord& record = result.records[0];
    EXPECT_EQ(record.step, 0);
    EXPECT_DOUBLE_EQ(record.output, 0.0);
    EXPECT_DOUBLE_EQ(record.error, 1.0);
    EXPECT_DOUBLE_EQ(record.control, 1.0);
}

// Проверка достижения порога ошибки в режиме Б
TEST(LoopSimulatorTest, ModeBSettles)
{
    Model12Plant plant(0.5, 1.0, 0);
    PidGains gains;
    gains.kp = 0.5;
    gains.ki = 0.5;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    LoopSimulator simulator;
    LoopConfig config;
    config.mode = SimulationMode::UntilSettled;
    config.epsilon = 0.05;
    config.settleHold = 3;
    config.maxSteps = 200;

    LoopResult result = simulator.run(plant, regulator, 1.0, config);
    EXPECT_TRUE(result.settled);
    EXPECT_LT(result.stepsDone, 200);
}

// Проверка предохранительного лимита шагов в режиме Б
TEST(LoopSimulatorTest, ModeBHitsStepLimit)
{
    Model12Plant plant(0.5, 1.0, 0);
    PidGains gains;
    gains.kp = 0.5;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    LoopSimulator simulator;
    LoopConfig config;
    config.mode = SimulationMode::UntilSettled;
    config.epsilon = 0.05;
    config.settleHold = 3;
    config.maxSteps = 5;

    // П-регулятор без интегрального канала: статическая ошибка не даёт установления
    LoopResult result = simulator.run(plant, regulator, 1.0, config);
    EXPECT_FALSE(result.settled);
    EXPECT_EQ(result.stepsDone, 5);
}

// Проверка прогона объекта без регулятора
TEST(LoopSimulatorTest, OpenLoopResponse)
{
    Model12Plant plant(0.5, 1.0, 0);
    LoopSimulator simulator;
    LoopResult result = simulator.runOpenLoop(plant, 1.0, 3, 1.0);
    ASSERT_EQ(result.records.size(), 3u);
    EXPECT_DOUBLE_EQ(result.records[0].output, 0.0);
    EXPECT_DOUBLE_EQ(result.records[1].output, 1.0);
    EXPECT_DOUBLE_EQ(result.records[2].output, 1.5);
    EXPECT_DOUBLE_EQ(result.records[0].control, 1.0);
}

// Проверка экспорта журнала шагов в csv-файл
TEST(LoopSimulatorTest, ExportCsvWritesHeader)
{
    Model12Plant plant(0.5, 1.0, 0);
    PidGains gains;
    gains.kp = 1.0;
    ControlLimits limits;
    PidRegulator regulator(gains, 1.0, limits);
    LoopSimulator simulator;
    LoopConfig config;
    config.steps = 2;

    LoopResult result = simulator.run(plant, regulator, 1.0, config);
    std::string path = "test_loop_export.csv";
    EXPECT_TRUE(simulator.exportCsv(result, path));
    EXPECT_TRUE(std::filesystem::exists(path));

    std::ifstream in(path);
    std::string header;
    std::getline(in, header);
    EXPECT_EQ(header, "step,time,setpoint,output,error,control");
    in.close();
    std::filesystem::remove(path);
}