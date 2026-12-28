// Практическая работа №6: TCP-сервер на контроллере PLCnext.
// Имитация серверной логики: класс "регулятора" по температурам считает мощности.
// Автор передаётся из CMake через определение AUTHOR.
#include <algorithm>
#include <array>
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

#ifndef AUTHOR
#define AUTHOR "неизвестно"
#endif

class Regulator {
public:
    // чем холоднее комната относительно 22 °C, тем больше мощность (0..1)
    std::array<double, 4> predict(const std::array<double, 5>& t) const {
        std::array<double, 4> p{};
        for (size_t i = 0; i < p.size(); ++i)
            p[i] = std::clamp((22.0 - t[i]) / 10.0, 0.0, 1.0);
        return p;
    }
};

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const int number = 6;
    const std::string title = "Реализация TCP-сервера на контроллере PLCnext";

    std::cout << "[Практическая №" << number << "] " << title << "\n";
    std::cout << "[Автор] " << AUTHOR << "\n\n";

    Regulator reg;
    auto p = reg.predict({18.0, 20.0, 22.0, 24.0, 5.0});
    std::cout << "Мощности:";
    for (double x : p) std::cout << ' ' << x;
    std::cout << std::endl;
    return 0;
}
