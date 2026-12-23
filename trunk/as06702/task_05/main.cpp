// Практическая работа №5: найденные проблемы и их исправление.
// Выводим таблицу проблем, которые встретились при работе над системой.
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

struct Problem {
    std::string symptom;   // что наблюдали
    std::string fix;       // как исправили
};

static void print_table(const std::vector<Problem>& list) {
    int n = 1;
    for (const auto& p : list) {
        std::cout << n++ << ") Проблема:  " << p.symptom << "\n"
                  << "   Решение:   " << p.fix << "\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "=== Практическая работа №5 ===\n"
              << "Тема: Найденные проблемы и их исправление\n"
              << "Выполнила: Голуб В. М.\n\n";

    const std::vector<Problem> problems = {
        {"окно программы закрывается сразу", "добавлено ожидание нажатия Enter"},
        {"вместо °C выводится ┬░C", "включена кодировка UTF-8 в консоли"},
        {"компилятор не находит nn.hpp", "заголовки положены рядом с исходником"},
        {"линковщик не находит -lc при -static", "сборка без -static"},
    };

    print_table(problems);
    std::cout << "\nВсего исправлено: " << problems.size() << std::endl;
    return 0;
}
