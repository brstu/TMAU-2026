#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

#include "ConsoleApp.h"

int main() {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    ConsoleApp app(std::cin, std::cout);
    return app.run("result.csv");
}
