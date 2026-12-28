#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "ConsoleApp.h"

TEST(ConsoleAppTest, StableModel19RunsAndPrintsTable) {
    // 3 шага, модель 1 (1.9), a1=0.5 a2=0.2 a3=0.1 b1=1.0, сигнал 1 (Step), амплитуда 1
    std::istringstream in("3 1 0.5 0.2 0.1 1.0 1 1\n");
    std::ostringstream out;
    ConsoleApp app(in, out);

    EXPECT_EQ(app.run(""), 0);
    const std::string text = out.str();
    EXPECT_NE(text.find("Модель 1.9"), std::string::npos);
    EXPECT_NE(text.find("1.9500"), std::string::npos);
}

TEST(ConsoleAppTest, UnstableModelWarnsAndUserCanAbort) {
    // 5 шагов, модель 1 (1.9), a1=1.5 a2=0 a3=0 b1=1, отмена 'n'
    std::istringstream in("5 1 1.5 0 0 1 n\n");
    std::ostringstream out;
    ConsoleApp app(in, out);

    EXPECT_EQ(app.run(""), 0);
    const std::string text = out.str();
    EXPECT_NE(text.find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
    EXPECT_NE(text.find("отменено"), std::string::npos);
}

TEST(ConsoleAppTest, UnstableModelWarnsAndUserCanContinue) {
    // 3 шага, модель 4 (1.1), a=2.0 b=1.0, подтверждение 'y', сигнал 1 (Step), амплитуда 1
    std::istringstream in("3 4 2.0 1.0 y 1 1\n");
    std::ostringstream out;
    ConsoleApp app(in, out);

    EXPECT_EQ(app.run(""), 0);
    const std::string text = out.str();
    EXPECT_NE(text.find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
    EXPECT_NE(text.find("7.0000"), std::string::npos);
}

TEST(ConsoleAppTest, NonlinearAndOdeModelsRunCleanly) {
    {
        std::istringstream in("3 2 0.5 0.1 1.0 0.5 1 1\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 0);
        EXPECT_NE(out.str().find("2.2811"), std::string::npos);
    }
    {
        std::istringstream in("3 3 1.0 1.0 0.2 1 1\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 0);
        EXPECT_NE(out.str().find("0.4880"), std::string::npos);
    }
    {
        std::istringstream in("2 5 0.0 2.0 -3.0 5.0 1 10.0\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 0);
        EXPECT_NE(out.str().find("10.0000"), std::string::npos);
    }
    {
        std::istringstream in("2 6 0.0 2.0 1.5 1 1.5\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 0);
        EXPECT_NE(out.str().find("0.0000"), std::string::npos);
    }
}

TEST(ConsoleAppTest, RejectsInvalidInputsGracefully) {
    {
        std::istringstream in("0\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 1);
    }
    {
        std::istringstream in("5 99\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 1);
    }
    {
        std::istringstream in("5 3 1.0 1.0 0.0\n");
        std::ostringstream out;
        EXPECT_EQ(ConsoleApp(in, out).run(""), 1);
    }
}
