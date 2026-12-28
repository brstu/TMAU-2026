// Практическая работа №5: TCP-клиент на ПК.
// Сеть здесь не используется (чтобы программа собиралась на любой системе),
// показана только обработка ответа контроллера: 4 мощности батарей в строке.
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

struct WorkInfo {
    int number;
    std::string title;
    std::string author;
};

// "0.11 0.65 0.07 1.30" -> {0.11, 0.65, 0.07, 1.0}, мощность ограничиваем 0..1
static std::vector<double> parse_powers(const std::string& reply) {
    std::istringstream in(reply);
    std::vector<double> p;
    double x;
    while (in >> x) p.push_back(std::clamp(x, 0.0, 1.0));
    return p;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const WorkInfo info{5, "Реализация TCP-клиента на ПК (Winsock)", "Ковалевич М. М."};

    std::cout << "=== Практическая работа №" << info.number << " ===\n";
    std::cout << info.title << "\n";
    std::cout << "Выполнил: " << info.author << "\n\n";

    const auto powers = parse_powers("0.11 0.65 0.07 1.30");
    for (size_t i = 0; i < powers.size(); ++i)
        std::cout << "Батарея " << i << ": мощность " << powers[i] << "\n";
    return 0;
}
