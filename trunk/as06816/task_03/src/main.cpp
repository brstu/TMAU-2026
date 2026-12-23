/** @file main.cpp @brief Точка входа в приложение ЛР №3. */
#include "Application.h"
#include "Examples.h"
#include <cstdlib>
#include <filesystem>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
#ifndef PLOT_SCRIPT
#define PLOT_SCRIPT "src/plot.py"
#endif

/** @brief Запускает интерактивную симуляцию или пакет отчётных экспериментов. */
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        if (argc == 3 && std::string(argv[1]) == "--examples")
            return generateExamples(argv[2], std::cout);
        if (argc != 1) {
            std::cerr << "Usage: TMAU_Lab3 [--examples OUTPUT_DIR]\n";
            return 1;
        }
        const PlotLauncher launch = [](const std::string& file) {
            const std::string cmd = std::string("python \"") + PLOT_SCRIPT + "\" \"" + file + "\"";
            return std::system(cmd.c_str());
        };
        return runApplication(std::cin, std::cout, launch);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
