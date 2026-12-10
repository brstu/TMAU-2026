/**
 * @file main.cpp
 * @brief Точка входа консольной программы САУ с ПИД-регулятором.
 */

#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ConsoleApp.h"

namespace {

void configureConsoleUtf8() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

} // namespace

/**
 * @brief Точка входа программы.
 * @param argc Число аргументов командной строки.
 * @param argv Массив аргументов командной строки (опционально --csv <путь>).
 * @return Код возврата процесса (0 — успех, 1 — ошибка).
 */
int main(int argc, char* argv[]) {
    configureConsoleUtf8();

    std::string csvPath = "pid_result.csv";
    if (argc >= 3 && std::string(argv[1]) == "--csv") {
        csvPath = argv[2];
    }

    ConsoleApp app(std::cin, std::cout);
    return app.run(csvPath);
}
