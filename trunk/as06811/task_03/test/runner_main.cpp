/**
 * @file runner_main.cpp
 * @brief Точка входа тестового исполняемого файла Google Test.
 */

#include <gtest/gtest.h>

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
