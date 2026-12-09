#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <iostream>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

bool isTestDiscoveryInvocation(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]).rfind("--gtest_list_tests", 0) == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    ::testing::InitGoogleMock(&argc, argv);
    if (!isTestDiscoveryInvocation(argc, argv)) {
        std::cout << "[as06811 | Вариант 10] Запуск модульных тестов Google Test\n";
    }
    return RUN_ALL_TESTS();
}
