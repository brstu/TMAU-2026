/**
 * @file test_plants.cpp
 * @brief Модульные тесты объектов управления и фабрики.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"
#include "PlantFactory.h"

TEST(Model1_9, StepResponseMatchesRecurrence) {
    Model1_9 m(0.5, 0.2, 0.1, 1.0);
    EXPECT_NEAR(m.calculateNext(1.0), 1.0, 1e-12);
    EXPECT_NEAR(m.calculateNext(1.0), 1.5, 1e-12);
    EXPECT_NEAR(m.calculateNext(1.0), 1.95, 1e-12);
    EXPECT_NEAR(m.getY(), 1.95, 1e-12);
}

TEST(Model1_9, SteadyStateGainIsBOverOneMinusSumOfA) {
    Model1_9 m(0.6, 0.2, 0.05, 0.3); // 0.3 / 0.15 = 2
    for (int i = 0; i < 500; ++i) m.calculateNext(10.0);
    EXPECT_NEAR(m.getY(), 20.0, 1e-6);
}

TEST(Model1_9, ResetRestoresZeroState) {
    Model1_9 m(0.5, 0.2, 0.1, 1.0);
    m.calculateNext(1.0);
    m.calculateNext(1.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.getY(), 0.0);
    EXPECT_NEAR(m.calculateNext(1.0), 1.0, 1e-12);
}

TEST(Model1_9, ImpulseResponseUsesAllThreeDelays) {
    Model1_9 model(0.0, 0.0, 0.25, 2.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(1.0), 2.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.5);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.125);
}

TEST(Model1_9, ResetClearsDelayedImpulseAndExternalOutputIsRespected) {
    Model1_9 model(0.5, 0.0, 0.25, 2.0);
    model.calculateNext(1.0);
    model.calculateNext(0.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 0.0);
    model.setY(4.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(0.0), 2.0);
}

TEST(Model2_3, StepResponseMatchesRecurrence) {
    Model2_3 m(0.8, 0.1, 0.5);
    EXPECT_NEAR(m.calculateNext(2.0), 1.0, 1e-12);
    EXPECT_NEAR(m.calculateNext(2.0), 1.8, 1e-12);
    EXPECT_NEAR(m.calculateNext(2.0), 2.34, 1e-12); // 0.8*1.8 - 0.1*1^2 + 1
}

TEST(Model2_3, IsNonlinear) {
    Model2_3 a(0.8, 0.1, 0.5), b(0.8, 0.1, 0.5);
    double ya = 0.0, yb = 0.0;
    for (int i = 0; i < 6; ++i) {
        ya = a.calculateNext(1.0);
        yb = b.calculateNext(2.0);
    }
    // Для линейной системы отклик на удвоенный вход был бы ровно вдвое больше
    EXPECT_GT(std::abs(yb - 2.0 * ya), 1e-3);
}

TEST(Model2_3, ResetRestoresZeroState) {
    Model2_3 m(0.8, 0.1, 0.5);
    m.calculateNext(5.0);
    m.calculateNext(5.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.getY(), 0.0);
    EXPECT_NEAR(m.calculateNext(2.0), 1.0, 1e-12);
}

TEST(Model3_7, EulerStepMatchesFormula) {
    Model3_7 m(0.0, 2.0, 0.5); // e^0 = 1
    EXPECT_NEAR(m.calculateNext(1.0), 1.0, 1e-12);   // 0 + 0.5*(0 + 2)
    EXPECT_NEAR(m.calculateNext(1.0), 1.5, 1e-12);   // 1 + 0.5*(-1 + 2)
    EXPECT_DOUBLE_EQ(m.timeStep(), 0.5);
}

TEST(Model3_7, ConvergesToBOverExpA) {
    Model3_7 m(-1.0, 0.5, 0.1);
    for (int i = 0; i < 2000; ++i) m.calculateNext(10.0);
    EXPECT_NEAR(m.getY(), 0.5 * 10.0 / std::exp(-1.0), 1e-6);
}

TEST(Model3_7, RejectsNonPositiveTimeStep) {
    EXPECT_THROW(Model3_7(0.0, 1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(Model3_7(0.0, 1.0, -1.0), std::invalid_argument);
}

TEST(Model, DiscretePlantsHaveUnitTimeStep) {
    EXPECT_DOUBLE_EQ(Model1_9(0, 0, 0, 1).timeStep(), 1.0);
    EXPECT_DOUBLE_EQ(Model2_3(0, 0, 1).timeStep(), 1.0);
}

TEST(PlantFactory, CreatesAllThreePlants) {
    EXPECT_EQ(makePlant(PlantType::Linear)->name(), "Linear 1.9");
    EXPECT_EQ(makePlant(PlantType::Nonlinear)->name(), "Nonlinear 2.3");
    EXPECT_EQ(makePlant(PlantType::DiffEquation)->name(), "Differential equation 3.7");
}

TEST(PlantFactory, DefaultPidUsesPlantTimeStepAndActuatorLimits) {
    const PlantType all[] = {PlantType::Linear, PlantType::Nonlinear, PlantType::DiffEquation};
    for (PlantType t : all) {
        const PidParams p = defaultPid(t);
        EXPECT_DOUBLE_EQ(p.dt, makePlant(t)->timeStep());
        EXPECT_DOUBLE_EQ(p.uMin, 0.0);
        EXPECT_DOUBLE_EQ(p.uMax, 100.0);
    }
    EXPECT_DOUBLE_EQ(defaultPid(PlantType::DiffEquation).dt, 0.1);
}

TEST(PlantFactory, LabelsAreFileFriendly) {
    EXPECT_EQ(plantLabel(PlantType::Linear), "Linear_1_9");
    EXPECT_EQ(plantLabel(PlantType::Nonlinear), "Nonlinear_2_3");
    EXPECT_EQ(plantLabel(PlantType::DiffEquation), "DiffEquation_3_7");
}
