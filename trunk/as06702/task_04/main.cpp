// Практическая работа №4: методика проверки системы.
// Сравниваем мощности из лога контроллера с мощностями, которые применила симуляция.
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

struct Check {
    std::string name;
    double controller;   // значение из лога контроллера
    double simulation;   // значение в симуляции на ПК
};

static bool close_enough(double a, double b, double eps) {
    return std::fabs(a - b) <= eps;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "Практическая работа №4\n"
              << "Тема: Методика проверки и результаты тестирования системы\n"
              << "Выполнила: Голуб В. М.\n\n";

    const std::vector<Check> checks = {
        {"Мощность батареи 0", 0.110, 0.11},
        {"Мощность батареи 1", 0.659, 0.66},
        {"Мощность батареи 2", 0.076, 0.08},
        {"Мощность батареи 3", 0.605, 0.60},
    };

    int ok = 0;
    for (const auto& c : checks) {
        const bool good = close_enough(c.controller, c.simulation, 0.01);
        std::cout << c.name << ": " << (good ? "совпадает" : "РАСХОЖДЕНИЕ") << "\n";
        if (good) ++ok;
    }
    std::cout << "\nПроверено совпадений: " << ok << " из " << checks.size() << std::endl;
    return ok == static_cast<int>(checks.size()) ? 0 : 1;
}
