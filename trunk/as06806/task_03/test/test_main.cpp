/**
 * @file test_main.cpp
 * @brief Точка входа модульных тестов Google Test / Google Mock.
 */

#include <gtest/gtest.h>

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
