#include "simulation.hpp"
#include <fstream>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ofstream csv("simulation.csv");
    if (!csv) {
        std::cerr << "Cannot open simulation.csv\n";
        return 1;
    }
    return lab::console(std::cin, std::cout, csv);
}
