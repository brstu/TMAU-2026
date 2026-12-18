#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "Application.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    const PlotLauncher launchPlot = [](const std::string& filename) {
        return std::system(("python src/plot.py " + filename).c_str());
    };
    return runApplication(std::cin, std::cout, writeSimulationCsv, launchPlot);
}
