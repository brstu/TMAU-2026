// Практическая работа №4: протокол обмена и сериализация данных.
// Показываем идею из работы: 5 температур превращаются в одну текстовую строку
// (как запрос к контроллеру) и затем разбираются обратно.
#include <array>
#include <cstdio>
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

// число -> строка: "T0 T1 T2 T3 Tулица\n"
static std::string serialize(const std::array<float, 5>& t) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%.3f %.3f %.3f %.3f %.3f\n",
                  t[0], t[1], t[2], t[3], t[4]);
    return buf;
}

// строка -> числа; false, если строка не разобралась
static bool parse(const std::string& line, std::array<float, 5>& t) {
    return std::sscanf(line.c_str(), "%f %f %f %f %f",
                       &t[0], &t[1], &t[2], &t[3], &t[4]) == 5;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "Практическая работа №4\n"
              << "Тема: Проектирование протокола обмена и сериализация данных\n"
              << "Выполнил: Ковалевич М. М.\n\n";

    std::array<float, 5> temps = {21.7f, 22.3f, 21.8f, 22.0f, 5.1f};
    std::string msg = serialize(temps);
    std::cout << "Сообщение: " << msg;

    std::array<float, 5> back{};
    std::cout << (parse(msg, back) ? "Разбор: успешно" : "Разбор: ошибка") << std::endl;
    return 0;
}
