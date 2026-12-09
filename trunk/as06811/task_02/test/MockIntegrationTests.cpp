#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "InteractiveCli.h"
#include "LinearModels.h"
#include "SimulationRunner.h"
#include "StabilityAnalyzer.h"

using ::testing::_;
using ::testing::InSequence;
using ::testing::Return;

class MockInputSource final : public InputSource {
public:
    MOCK_METHOD(double, evaluate, (int stepIndex), (const, override));
};

class MockControlModel final : public ControlModel {
public:
    MOCK_METHOD(double, nextValue, (double u), (override));
    MOCK_METHOD(void, reset, (), (override));
    MOCK_METHOD(std::string, title, (), (const, override));
    MOCK_METHOD(std::string, csvName, (), (const, override));
    MOCK_METHOD(std::string, formula, (), (const, override));
};

TEST(MockIntegrationTests, InputSourceQueriedSequentially) {
    MockInputSource mockInput;
    Model1_10 model(0.5, 1.0, 0.0);

    {
        InSequence seq;
        EXPECT_CALL(mockInput, evaluate(0)).WillOnce(Return(2.0));
        EXPECT_CALL(mockInput, evaluate(1)).WillOnce(Return(0.0));
        EXPECT_CALL(mockInput, evaluate(2)).WillOnce(Return(-1.0));
    }

    const auto records = SimulationRunner::run(model, mockInput, 3);
    ASSERT_EQ(records.size(), 3u);
    EXPECT_NEAR(records[0].output, 2.0, 1e-9);
    EXPECT_NEAR(records[1].output, 1.0, 1e-9);
    EXPECT_NEAR(records[2].output, -0.5, 1e-9);
}

TEST(MockIntegrationTests, ControlModelResetsAndReceivesHarmonicInputs) {
    MockControlModel mockModel;
    WaveformSource harmonic(WaveformKind::Harmonic, 1.0);

    {
        InSequence seq;
        EXPECT_CALL(mockModel, reset()).Times(1);
        EXPECT_CALL(mockModel, nextValue(::testing::DoubleNear(0.0, 1e-12))).WillOnce(Return(0.0));
        EXPECT_CALL(mockModel, nextValue(::testing::DoubleNear(std::sin(1.0), 1e-12))).WillOnce(Return(1.0));
        EXPECT_CALL(mockModel, nextValue(::testing::DoubleNear(std::sin(2.0), 1e-12))).WillOnce(Return(2.0));
    }

    const auto records = SimulationRunner::run(mockModel, harmonic, 3);
    ASSERT_EQ(records.size(), 3u);
    EXPECT_DOUBLE_EQ(records[2].output, 2.0);
}

TEST(MockIntegrationTests, ControlModelOverflowTriggersRuntimeError) {
    MockControlModel mockModel;
    WaveformSource impulse(WaveformKind::Impulse, 1.0);

    EXPECT_CALL(mockModel, reset()).Times(1);
    EXPECT_CALL(mockModel, nextValue(_)).WillOnce(Return(1.0e12));

    EXPECT_THROW(SimulationRunner::run(mockModel, impulse, 3), std::runtime_error);
}

TEST(MockIntegrationTests, CliPrintsStabilityWarningAndAllowsAbort) {
    std::istringstream in("5\n1\n1.2\n1.0\n0.5\nn\n");
    std::ostringstream out;
    InteractiveCli cli(in, out);

    EXPECT_EQ(cli.execute(""), 0);
    EXPECT_NE(out.str().find("неустойчива"), std::string::npos);
    EXPECT_NE(out.str().find("отменено"), std::string::npos);
}

TEST(MockIntegrationTests, CliRunsStableModel110AndPrintsTable) {
    std::istringstream in("5\n1\n0.6\n1.0\n0.5\n1\n");
    std::ostringstream out;
    InteractiveCli cli(in, out);

    EXPECT_EQ(cli.execute(""), 0);
    EXPECT_NE(out.str().find("Система устойчива"), std::string::npos);
    EXPECT_NE(out.str().find("3.2856"), std::string::npos);
}

TEST(MockIntegrationTests, CliRunsModels22And34AndWritesCsv) {
    const std::string csvFile = "cli_test_tmp.csv";
    {
        std::istringstream in("3\n2\n0.5\n2.0\n-0.5\n0.8\n2\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(csvFile), 0);
        EXPECT_NE(out.str().find("Модель 2.2"), std::string::npos);
        EXPECT_NE(out.str().find("1.6000"), std::string::npos);
    }
    std::remove(csvFile.c_str());

    {
        std::istringstream in("3\n3\n1.0\n0.1\n1.0\n3\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 0);
        EXPECT_NE(out.str().find("Модель 3.4"), std::string::npos);
        EXPECT_NE(out.str().find("0.9000"), std::string::npos);
    }
}

TEST(MockIntegrationTests, CliRunsModels11And23AndContinuesUnstable) {
    {
        std::istringstream in("3\n4\n0.5\n2.0\n1\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 0);
        EXPECT_NE(out.str().find("Модель 1.1"), std::string::npos);
        EXPECT_NE(out.str().find("3.5000"), std::string::npos);
    }
    {
        std::istringstream in("2\n5\n0.5\n2.0\n0.4\n1\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 0);
        EXPECT_NE(out.str().find("Модель 2.3"), std::string::npos);
        EXPECT_NE(out.str().find("1.8000"), std::string::npos);
    }
    {
        std::istringstream in("3\n1\n1.2\n1.0\n0.0\ny\n1\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 0);
        EXPECT_NE(out.str().find("неустойчива"), std::string::npos);
        EXPECT_NE(out.str().find("Модель 1.10"), std::string::npos);
    }
}

TEST(MockIntegrationTests, CliHandlesInvalidInputAndParameterErrors) {
    {
        std::istringstream in("abc\n0\n4\n1\n0.5\n1.0\n0.0\n1\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 0);
        EXPECT_NE(out.str().find("конечное число"), std::string::npos);
        EXPECT_NE(out.str().find("целое число"), std::string::npos);
    }
    {
        std::istringstream in("3\n2\n0.5\n1.0\n2.0\n1.0\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 1);
        EXPECT_NE(out.str().find("Umax не может быть меньше Umin"), std::string::npos);
    }
    {
        std::istringstream in("3\n3\n1.0\n0.0\n1.0\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 1);
        EXPECT_NE(out.str().find("должен быть больше нуля"), std::string::npos);
    }
    {
        std::istringstream in("3\n5\n0.5\n1.0\n-0.5\n");
        std::ostringstream out;
        InteractiveCli cli(in, out);
        EXPECT_EQ(cli.execute(""), 1);
        EXPECT_NE(out.str().find("delta не может быть отрицательной"), std::string::npos);
    }
}

TEST(MockIntegrationTests, StabilityAnalyzerHandlesComplexPolesAndEmptyRoots) {
    class EmptyRootsLinearModel final : public ControlModel {
    public:
        double nextValue(double u) override { return u; }
        void reset() override {}
        std::string title() const override { return "Stub"; }
        std::string csvName() const override { return "Stub"; }
        std::string formula() const override { return "y=u"; }
        bool supportsStabilityCheck() const override { return true; }
    };

    EmptyRootsLinearModel stub;
    const auto emptyRes = StabilityAnalyzer::evaluate(stub);
    EXPECT_EQ(emptyRes.state, StabilityState::NotApplicable);

    StabilityCheckResult complexRes;
    complexRes.state = StabilityState::Unstable;
    complexRes.maxPoleRadius = 1.25;
    complexRes.roots = {{0.0, 1.25}, {0.0, -1.25}};
    complexRes.explanation = "Complex poles";
    const std::string msg = StabilityAnalyzer::buildWarning(complexRes, "TestModel");
    EXPECT_NE(msg.find("+1.250000j"), std::string::npos);
    EXPECT_NE(msg.find("-1.250000j"), std::string::npos);
}


