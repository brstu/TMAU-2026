// Практическая работа №6: ограничения программы и пути улучшения.
// Показываем одно из улучшений: повторные попытки подключения вместо
// единственной попытки (в текущей версии программы повторов нет).
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

// имитация подключения: успешно только с третьей попытки
static bool try_connect(int attempt) {
    return attempt >= 3;
}

static void print_list(const std::string& title, const std::vector<std::string>& items) {
    std::cout << title << ":\n";
    for (const auto& s : items) std::cout << "  - " << s << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "[Практическая работа №6] Ограничения программы и пути улучшения\n"
              << "[Выполнила] Голуб В. М.\n\n";

    print_list("Ограничения", {
        "нет тайм-аута в recv",
        "сервер обслуживает одного клиента",
        "обмен идёт открытым текстом",
    });
    std::cout << "\n";
    print_list("Улучшения", {
        "тайм-аут и повторное подключение",
        "доучивание сети на длинных эпизодах с шумом",
    });

    std::cout << "\nДемонстрация повторных попыток подключения:\n";
    for (int attempt = 1; attempt <= 5; ++attempt) {
        const bool ok = try_connect(attempt);
        std::cout << "  попытка " << attempt << ": " << (ok ? "успешно" : "неудача") << "\n";
        if (ok) break;
    }
    std::cout << std::flush;
    return 0;
}
