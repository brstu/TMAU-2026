#include <gtest/gtest.h>
#include <sstream>
#include <type_traits>
#include "Application.h"

TEST(ApplicationFactory, CreatesLinearModelAndChecksStableParameter) {
    std::ostringstream messages;
    auto model = createModel(1, 0.6, 1.0, 0.2, 0.1, messages);
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->name(), "Model 1.4 (linear)");
    EXPECT_TRUE(messages.str().empty());
}

TEST(ApplicationFactory, WarnsForUnstableLinearModel) {
    std::ostringstream messages;
    auto model = createModel(1, 1.2, 1.0, 0.2, 0.1, messages);
    ASSERT_NE(model, nullptr);
    EXPECT_NE(messages.str().find("Предупреждение"), std::string::npos);
}

TEST(ApplicationFactory, CreatesNonlinearModel) {
    std::ostringstream messages;
    auto model = createModel(2, 2.5, 0.3, 0.2, 0.1, messages);
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->name(), "Model 2.8 (nonlinear)");
    EXPECT_TRUE(messages.str().empty());
}

TEST(ApplicationFactory, CreatesDifferentialModel) {
    std::ostringstream messages;
    auto model = createModel(3, 0.6, 0.5, 0.2, 0.1, messages);
    ASSERT_NE(model, nullptr);
    EXPECT_EQ(model->name(), "Model 3.2 (differential)");
}

TEST(ApplicationFactory, RejectsUnknownModelNumber) {
    std::ostringstream messages;
    auto model = createModel(99, 0.6, 1.0, 0.2, 0.1, messages);
    EXPECT_EQ(model, nullptr);
    EXPECT_NE(messages.str().find("Неизвестный номер модели"), std::string::npos);
}

TEST(Application, BuildsExpectedCsvFileName) {
    EXPECT_EQ(makeResultsFileName(2, 3), "model_2_signal_3.csv");
}
