#include <iostream>

#include "app.hpp"

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/// @brief Точка входа: запускает диалоговую программу в консоли.
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    return runApp(std::cin, std::cout, DOC_DIR, PLOT_SCRIPT);
}
