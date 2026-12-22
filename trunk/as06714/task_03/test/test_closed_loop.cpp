/**
 * @file test_closed_loop.cpp
 * @brief Тесты замкнутого контура, режимов А/Б, переключения объекта и показателей качества.
 */
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

#include "ClosedLoop.h"
#include "DrivenModel3_1.h"
#include "Model1_7.h"
#include "Model2_9.h"
#include "Model3_1.h"
#include "PIDController.h"
#include "Plant.h"

namespace {

    const PlantParams kParams;

    SimConfig modeA(int steps) {
        SimConfig c;
        c.mode = SimMode::FixedSteps;
        c.steps = steps;
        return c;
    }

    SimConfig modeB(double eps, int hold, int maxSteps = 10000) {
        SimConfig c;
        c.mode = SimMode::UntilSettled;
        c.epsilon = eps;
        c.holdSteps = hold;
        c.maxSteps = maxSteps;
        return c;
    }

    // ---------- выбор объекта управления

    TEST(PlantTest, MenuItemsMapToPlants) {
        PlantKind kind = PlantKind::Linear17;
        ASSERT_TRUE(plantFromMenu(2, kind));
        EXPECT_EQ(kind, PlantKind::Nonlinear29);
        ASSERT_TRUE(plantFromMenu(3, kind));
        EXPECT_EQ(kind, PlantKind::Decay31);
        ASSERT_TRUE(plantFromMenu(4, kind));
        EXPECT_EQ(kind, PlantKind::Driven31);
        ASSERT_TRUE(plantFromMenu(1, kind));
        EXPECT_EQ(kind, PlantKind::Linear17);
        EXPECT_FALSE(plantFromMenu(0, kind));
        EXPECT_FALSE(plantFromMenu(5, kind));
        EXPECT_EQ(kind, PlantKind::Linear17); // при ошибке значение не меняется
    }

    TEST(PlantTest, FactoryCreatesModelsOfTask1) {
        EXPECT_NE(dynamic_cast<Model1_7*>(makePlant(PlantKind::Linear17, kParams).get()), nullptr);
        EXPECT_NE(dynamic_cast<Model2_9*>(makePlant(PlantKind::Nonlinear29, kParams).get()), nullptr);
        auto decay = makePlant(PlantKind::Decay31, kParams);
        EXPECT_NE(dynamic_cast<Model3_1*>(decay.get()), nullptr);
        EXPECT_EQ(dynamic_cast<DrivenModel3_1*>(decay.get()), nullptr);
        // модель с нагревателем — наследник Model3_1 из ПР №1
        EXPECT_NE(dynamic_cast<Model3_1*>(makePlant(PlantKind::Driven31, kParams).get()), nullptr);
    }

    TEST(PlantTest, NamesAndTimeSteps) {
        EXPECT_EQ(plantName(PlantKind::Linear17), "Linear_1_7");
        EXPECT_EQ(plantName(PlantKind::Nonlinear29), "Nonlinear_2_9");
        EXPECT_EQ(plantName(PlantKind::Decay31), "DiffEquation_3_1");
        EXPECT_EQ(plantName(PlantKind::Driven31), "DiffEquation_3_1_driven");
        EXPECT_DOUBLE_EQ(plantTimeStep(PlantKind::Linear17, kParams), 1.0);
        EXPECT_DOUBLE_EQ(plantTimeStep(PlantKind::Nonlinear29, kParams), 1.0);
        EXPECT_DOUBLE_EQ(plantTimeStep(PlantKind::Decay31, kParams), 0.1);
        EXPECT_DOUBLE_EQ(plantTimeStep(PlantKind::Driven31, kParams), 0.1);
    }

    // ---------- модель 3.1: без входа и с нагревателем

    TEST(Model31Test, DecayIgnoresController) {
        // y_k = 30 * 0.9^k при любом регуляторе: вход в уравнение 3.1 не входит
        auto plant = makePlant(PlantKind::Decay31, kParams);
        PIDController pid({ 2.5, 3.0, 0.02 }, 0.1, 0.0, 100.0);
        const SimResult r = simulateClosedLoop(*plant, pid, 20.0, modeA(150));
        for (const auto& s : r.samples) {
            EXPECT_NEAR(s.y, 30.0 * std::pow(0.9, s.k), 1e-9);
        }
        // ошибка растёт, интеграл выводит нагреватель на предел, но толку нет
        EXPECT_DOUBLE_EQ(r.samples.back().u, 100.0);
        EXPECT_NEAR(r.samples.back().e, 20.0, 1e-4);
    }

    TEST(Model31Test, DrivenModelKeepsFreeMotionOfTask1) {
        // при u = 0 модель с нагревателем повторяет Model3_1 из ПР №1
        DrivenModel3_1 driven(1.0, 2.0, 0.1, 5.0);
        Model3_1 original(1.0, 0.1, 5.0);
        for (int k = 0; k < 20; ++k) {
            EXPECT_DOUBLE_EQ(driven.calculateNext(0.0), original.calculateNext(0.0));
        }
        // с входом: y1 = 0.9*y0 + dt*b*u = 0.9*5 + 0.1*2*3 = 5.1
        driven.reset();
        EXPECT_DOUBLE_EQ(driven.getY(), 5.0);
        EXPECT_NEAR(driven.calculateNext(3.0), 5.1, 1e-12);
        EXPECT_NEAR(driven.getY(), 5.1, 1e-12);
    }

    // ---------- режим А

    TEST(ModeATest, ProducesExactlyNSamples) {
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 1, 0, 0 }, 0.1);
        const SimResult r = simulateClosedLoop(*plant, pid, 10.0, modeA(25));
        ASSERT_EQ(r.samples.size(), 25u);
        EXPECT_FALSE(r.settled);
        for (size_t i = 0; i < r.samples.size(); ++i) {
            EXPECT_EQ(r.samples[i].k, static_cast<int>(i));
            EXPECT_NEAR(r.samples[i].t, 0.1 * static_cast<double>(i), 1e-12);
            EXPECT_DOUBLE_EQ(r.samples[i].w, 10.0);
            EXPECT_DOUBLE_EQ(r.samples[i].e, r.samples[i].w - r.samples[i].y);
        }
    }

    TEST(ModeATest, HandCalculatedProportionalLoop) {
        // Model 3.1 с нагревателем (a = 1, b = 1, dt = 0.1), Kp = 1, w = 10:
        // y(k+1) = y + 0.1*(-y + (10 - y)) = 0.8*y + 1  ->  0, 1, 1.8, 2.44
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 1, 0, 0 }, 0.1);
        const SimResult r = simulateClosedLoop(*plant, pid, 10.0, modeA(4));
        EXPECT_NEAR(r.samples[0].y, 0.0, 1e-12);
        EXPECT_NEAR(r.samples[0].u, 10.0, 1e-12);
        EXPECT_NEAR(r.samples[1].y, 1.0, 1e-12);
        EXPECT_NEAR(r.samples[2].y, 1.8, 1e-12);
        EXPECT_NEAR(r.samples[3].y, 2.44, 1e-12);
        EXPECT_NEAR(r.samples[3].u, 7.56, 1e-12);
    }

    TEST(ModeATest, HandCalculatedLinear17Loop) {
        // Model 1.7 (a = 0.6, b1 = 0.5, b2 = 0.3, b3 = 0.2), Kp = 0.5, w = 10:
        // u0 = 5, y1 = 0.5*5 = 2.5; u1 = 3.75, y2 = 1.5 + 1.875 + 1.5 = 4.875;
        // u2 = 2.5625, y3 = 2.925 + 1.28125 + 1.125 + 1 = 6.33125
        auto plant = makePlant(PlantKind::Linear17, kParams);
        PIDController pid({ 0.5, 0, 0 }, 1.0);
        const SimResult r = simulateClosedLoop(*plant, pid, 10.0, modeA(4));
        EXPECT_NEAR(r.samples[1].y, 2.5, 1e-12);
        EXPECT_NEAR(r.samples[1].u, 3.75, 1e-12);
        EXPECT_NEAR(r.samples[2].y, 4.875, 1e-12);
        EXPECT_NEAR(r.samples[3].y, 6.33125, 1e-12);
    }

    TEST(ModeATest, HandCalculatedNonlinear29Loop) {
        // Model 2.9 (a = 0.7, b = 1), Kp = 1, w = 4: u0 = 4, y1 = sqrt(4) = 2;
        // u1 = 2, y2 = 1.4 + sqrt(2)
        auto plant = makePlant(PlantKind::Nonlinear29, kParams);
        PIDController pid({ 1, 0, 0 }, 1.0);
        const SimResult r = simulateClosedLoop(*plant, pid, 4.0, modeA(3));
        EXPECT_NEAR(r.samples[1].y, 2.0, 1e-12);
        EXPECT_NEAR(r.samples[1].u, 2.0, 1e-12);
        EXPECT_NEAR(r.samples[2].y, 1.4 + std::sqrt(2.0), 1e-12);
    }

    struct StaticCase {
        PlantKind kind;
        double kp;
        double expectedY; // установившийся выход П-регулятора при w = 10
    };

    class StaticErrorTest : public testing::TestWithParam<StaticCase> {};

    TEST_P(StaticErrorTest, ProportionalControlLeavesStaticError) {
        const auto c = GetParam();
        auto plant = makePlant(c.kind, kParams);
        PIDController pid({ c.kp, 0, 0 }, plantTimeStep(c.kind, kParams));
        const SimResult r = simulateClosedLoop(*plant, pid, 10.0, modeA(3000));
        EXPECT_NEAR(r.samples.back().y, c.expectedY, 1e-6);
    }

    INSTANTIATE_TEST_SUITE_P(Plants, StaticErrorTest, testing::Values(
        // Model 3.1 с нагревателем: y = Kp*b/(a + Kp*b)*w
        StaticCase{ PlantKind::Driven31, 3.0, 7.5 },
        StaticCase{ PlantKind::Driven31, 1.0, 5.0 },
        // Model 1.7: усиление объекта (b1 + b2 + b3)/(1 - a) = 2.5, y = 2.5Kp/(1 + 2.5Kp)*w
        StaticCase{ PlantKind::Linear17, 0.4, 5.0 },
        StaticCase{ PlantKind::Linear17, 0.2, 10.0 / 3.0 },
        // Model 2.9: y = sqrt(Kp*(w - y))/0.3, при Kp = 0.09: y = sqrt(0.09*(10 - y))/0.3
        // -> y^2 = 10 - y -> y = (sqrt(41) - 1)/2
        StaticCase{ PlantKind::Nonlinear29, 0.09, (std::sqrt(41.0) - 1.0) / 2.0 }
    ), [](const auto& info) { return "case" + std::to_string(info.index); });

    struct TunedCase {
        PlantKind kind;
        PidGains gains;
        double setpoint;
    };

    class TunedLoopTest : public testing::TestWithParam<TunedCase> {};

    TEST_P(TunedLoopTest, IntegralTermRemovesStaticError) {
        const auto c = GetParam();
        auto plant = makePlant(c.kind, kParams);
        PIDController pid(c.gains, plantTimeStep(c.kind, kParams), 0.0, 100.0);
        const SimResult r = simulateClosedLoop(*plant, pid, c.setpoint, modeA(300));
        EXPECT_NEAR(r.samples.back().y, c.setpoint, 1e-3);
        const QualityMetrics m = computeMetrics(r.samples);
        EXPECT_LT(m.overshoot, 20.0);
        EXPECT_GE(m.settlingTime, 0.0);
        for (const auto& s : r.samples) {
            EXPECT_GE(s.u, 0.0);
            EXPECT_LE(s.u, 100.0);
        }
    }

    INSTANTIATE_TEST_SUITE_P(Setpoints, TunedLoopTest, testing::Values(
        TunedCase{ PlantKind::Linear17, { 0.5, 0.2, 0.2 }, 10.0 },
        TunedCase{ PlantKind::Linear17, { 0.5, 0.2, 0.2 }, 30.0 },
        TunedCase{ PlantKind::Nonlinear29, { 4.0, 1.5, 0.6 }, 10.0 },
        TunedCase{ PlantKind::Nonlinear29, { 4.0, 1.5, 0.6 }, 30.0 },
        TunedCase{ PlantKind::Driven31, { 2.5, 3.0, 0.02 }, 10.0 },
        TunedCase{ PlantKind::Driven31, { 2.5, 3.0, 0.02 }, 30.0 }
    ), [](const auto& info) { return "case" + std::to_string(info.index); });

    TEST(ModeATest, PlantSwitchingKeepsLoopIndependent) {
        // Одна и та же функция работает с любым объектом через интерфейс Model
        for (int item = 1; item <= kPlantCount; ++item) {
            PlantKind kind = PlantKind::Linear17;
            ASSERT_TRUE(plantFromMenu(item, kind));
            auto plant = makePlant(kind, kParams);
            PIDController pid({ 0.5, 0.1, 0 }, plantTimeStep(kind, kParams), 0.0, 100.0);
            const SimResult r = simulateClosedLoop(*plant, pid, 20.0, modeA(10));
            EXPECT_EQ(r.samples.size(), 10u);
            EXPECT_GT(r.samples.back().y, 0.0);
        }
    }

    TEST(ModeATest, RepeatedRunsAreIdentical) {
        // Объект и регулятор сбрасываются перед симуляцией
        auto plant = makePlant(PlantKind::Linear17, kParams);
        PIDController pid({ 0.5, 0.2, 0.2 }, 1.0, 0.0, 100.0);
        const SimResult first = simulateClosedLoop(*plant, pid, 20.0, modeA(30));
        const SimResult second = simulateClosedLoop(*plant, pid, 20.0, modeA(30));
        for (size_t i = 0; i < first.samples.size(); ++i) {
            EXPECT_DOUBLE_EQ(first.samples[i].y, second.samples[i].y);
        }
    }

    // ---------- режим Б

    TEST(ModeBTest, StopsWhenErrorStaysWithinEpsilon) {
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 2.5, 3.0, 0.02 }, 0.1, 0.0, 100.0);
        const SimResult r = simulateClosedLoop(*plant, pid, 20.0, modeB(0.01, 5));
        ASSERT_TRUE(r.settled);
        EXPECT_EQ(r.settledAt, static_cast<int>(r.samples.size()) - 1);
        ASSERT_GE(r.samples.size(), 5u);
        for (size_t i = r.samples.size() - 5; i < r.samples.size(); ++i) {
            EXPECT_LE(std::fabs(r.samples[i].e), 0.01);
        }
        // перед этими пятью тактами ошибка была больше epsilon
        EXPECT_GT(std::fabs(r.samples[r.samples.size() - 6].e), 0.01);
    }

    TEST(ModeBTest, SingleHitStopsNoLaterThanHold) {
        auto plantA = makePlant(PlantKind::Linear17, kParams);
        auto plantB = makePlant(PlantKind::Linear17, kParams);
        PIDController pidA({ 0.5, 0.2, 0.2 }, 1.0, 0.0, 100.0);
        PIDController pidB({ 0.5, 0.2, 0.2 }, 1.0, 0.0, 100.0);
        const SimResult once = simulateClosedLoop(*plantA, pidA, 20.0, modeB(0.5, 1));
        const SimResult hold = simulateClosedLoop(*plantB, pidB, 20.0, modeB(0.5, 5));
        ASSERT_TRUE(once.settled);
        ASSERT_TRUE(hold.settled);
        EXPECT_LE(std::fabs(once.samples.back().e), 0.5);
        EXPECT_LT(once.samples.size(), hold.samples.size());
    }

    TEST(ModeBTest, LargerEpsilonStopsEarlier) {
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 2.5, 3.0, 0.02 }, 0.1, 0.0, 100.0);
        const SimResult coarse = simulateClosedLoop(*plant, pid, 20.0, modeB(1.0, 3));
        const SimResult fine = simulateClosedLoop(*plant, pid, 20.0, modeB(0.001, 3));
        ASSERT_TRUE(coarse.settled);
        ASSERT_TRUE(fine.settled);
        EXPECT_LT(coarse.samples.size(), fine.samples.size());
    }

    TEST(ModeBTest, StaticErrorNeverSettles) {
        // П-регулятор оставляет статическую ошибку 2.5 > epsilon
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 3.0, 0, 0 }, 0.1);
        const SimResult r = simulateClosedLoop(*plant, pid, 10.0, modeB(0.1, 5, 500));
        EXPECT_FALSE(r.settled);
        EXPECT_EQ(r.settledAt, -1);
        EXPECT_EQ(r.samples.size(), 500u);
    }

    TEST(ModeBTest, DivergingLoopStops) {
        // Kp = 50 > Ku = 19: корень 1 - 0.1*(1 + 50) = -4.1, процесс расходится (модель 3.1 с нагревателем)
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 50.0, 0, 0 }, 0.1);
        const SimResult r = simulateClosedLoop(*plant, pid, 10.0, modeB(0.1, 5, 100000));
        EXPECT_FALSE(r.settled);
        EXPECT_LT(r.samples.size(), 100000u);
        EXPECT_FALSE(std::isfinite(r.samples.back().e));
    }

    TEST(ModeConfigTest, InvalidConfigThrows) {
        auto plant = makePlant(PlantKind::Driven31, kParams);
        PIDController pid({ 1, 0, 0 }, 0.1);
        EXPECT_THROW(simulateClosedLoop(*plant, pid, 1.0, modeA(0)), std::invalid_argument);
        EXPECT_THROW(simulateClosedLoop(*plant, pid, 1.0, modeB(0.0, 1)), std::invalid_argument);
        EXPECT_THROW(simulateClosedLoop(*plant, pid, 1.0, modeB(0.1, 0)), std::invalid_argument);
        EXPECT_THROW(simulateClosedLoop(*plant, pid, 1.0, modeB(0.1, 1, 0)), std::invalid_argument);
    }

    // ---------- mock-объект управления (Google Mock)

    class MockModel : public Model {
    public:
        MOCK_METHOD(double, calculateNext, (double u), (override));
        MOCK_METHOD(void, reset, (), (override));
    };

    TEST(LoopMockTest, ResetThenControllerOutputGoesToPlant) {
        // Выход mock-объекта не меняется (0), поэтому e = w на каждом такте,
        // а П-регулятор каждый раз выдаёт Kp*w = 2*3 = 6
        testing::StrictMock<MockModel> plant;
        testing::InSequence order;
        EXPECT_CALL(plant, reset()).Times(1);
        EXPECT_CALL(plant, calculateNext(testing::DoubleEq(6.0)))
            .Times(4)
            .WillRepeatedly(testing::Return(0.0));
        PIDController pid({ 2.0, 0, 0 }, 1.0);
        const SimResult r = simulateClosedLoop(plant, pid, 3.0, modeA(4));
        EXPECT_EQ(r.samples.size(), 4u);
    }

    TEST(LoopMockTest, IntegralGrowsWhenPlantDoesNotRespond) {
        // И-регулятор, Ki = 1, dt = 1, e = 2 всё время: u = 2, 4, 6
        testing::NiceMock<MockModel> plant;
        testing::InSequence order;
        EXPECT_CALL(plant, calculateNext(testing::DoubleEq(2.0)));
        EXPECT_CALL(plant, calculateNext(testing::DoubleEq(4.0)));
        EXPECT_CALL(plant, calculateNext(testing::DoubleEq(6.0)));
        PIDController pid({ 0, 1.0, 0 }, 1.0);
        simulateClosedLoop(plant, pid, 2.0, modeA(3));
    }

    // ---------- объект без регулятора

    TEST(OpenLoopTest, FirstOrderStepResponse) {
        // Model 3.1 с нагревателем, u = 1: y_k = 1 - 0.9^k
        auto plant = makePlant(PlantKind::Driven31, kParams);
        const auto samples = simulateOpenLoop(*plant, 1.0, 20, 0.1);
        ASSERT_EQ(samples.size(), 20u);
        for (const auto& s : samples) {
            EXPECT_NEAR(s.y, 1.0 - std::pow(0.9, s.k), 1e-12);
            EXPECT_DOUBLE_EQ(s.u, 1.0);
        }
        EXPECT_NEAR(samples[5].t, 0.5, 1e-12);
    }

    TEST(OpenLoopTest, NegativeStepsGiveEmptyTable) {
        auto plant = makePlant(PlantKind::Driven31, kParams);
        EXPECT_TRUE(simulateOpenLoop(*plant, 1.0, -3, 0.1).empty());
    }

    // ---------- показатели качества

    std::vector<LoopSample> makeSamples(const std::vector<double>& ys, double w, double dt = 1.0) {
        std::vector<LoopSample> out;
        for (size_t i = 0; i < ys.size(); ++i) {
            LoopSample s;
            s.k = static_cast<int>(i);
            s.t = dt * static_cast<double>(i);
            s.w = w;
            s.y = ys[i];
            s.e = w - ys[i];
            s.u = 2.0 * s.e;
            out.push_back(s);
        }
        return out;
    }

    TEST(MetricsTest, HandCalculatedValues) {
        // w = 10: выход 0, 5, 9.5, 11, 10.1, 10.0
        const auto samples = makeSamples({ 0, 5, 9.5, 11, 10.1, 10.0 }, 10.0);
        const QualityMetrics m = computeMetrics(samples);
        EXPECT_NEAR(m.overshoot, 10.0, 1e-12);       // (11 - 10)/10
        EXPECT_NEAR(m.riseTime, 1.0, 1e-12);         // 10 % на t = 1, 90 % на t = 2
        EXPECT_NEAR(m.settlingTime, 4.0, 1e-12);     // последний выход из ±0.2 на t = 3
        EXPECT_NEAR(m.steadyError, 0.0, 1e-12);
        EXPECT_NEAR(m.iae, 10 + 5 + 0.5 + 1 + 0.1 + 0, 1e-12);
        EXPECT_NEAR(m.maxControl, 20.0, 1e-12);
    }

    TEST(MetricsTest, NotSettledProcess) {
        const auto samples = makeSamples({ 0, 2, 4, 5 }, 10.0);
        const QualityMetrics m = computeMetrics(samples);
        EXPECT_DOUBLE_EQ(m.overshoot, 0.0);
        EXPECT_LT(m.riseTime, 0.0);
        EXPECT_LT(m.settlingTime, 0.0);
        EXPECT_NEAR(m.steadyError, 5.0, 1e-12);
    }

    TEST(MetricsTest, EmptyTable) {
        const QualityMetrics m = computeMetrics({});
        EXPECT_DOUBLE_EQ(m.iae, 0.0);
        EXPECT_LT(m.settlingTime, 0.0);
    }

} // namespace
