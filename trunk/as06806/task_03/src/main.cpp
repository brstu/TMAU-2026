/**
 * @file main.cpp
 * @brief Точка входа консольного модуля ПР №3 (вариант 9, as06806).
 */

#include <iostream>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ConsoleApp.h"

namespace {

struct CliArguments {
    std::string csvOutput = "pid_result.csv";
};

void enableUtf8CodePage() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

CliArguments parseCli(int argc, char* argv[]) {
    CliArguments args;
    for (int idx = 1; idx + 1 < argc; ++idx) {
        if (std::string_view(argv[idx]) == "--csv") {
            args.csvOutput = argv[idx + 1];
            break;
        }
    }
    return args;
}

} // namespace

/**
 * @brief Запускает диалоговую сессию настройки и моделирования САУ.
 */
int main(int argc, char* argv[]) {
    enableUtf8CodePage();
    const CliArguments options = parseCli(argc, argv);
    ConsoleApp session(std::cin, std::cout);
    return session.run(options.csvOutput);
}
