/// @file main.cpp
/// Консольное меню, серия опытов и экспорт CSV.
#include "Simulation.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#endif

/// Поток ввода закрылся до завершения настройки опыта.
class InputInterrupted final : public std::runtime_error {
public:
    /// Создаёт исключение с сообщением для консоли.
    InputInterrupted() : std::runtime_error("Ввод прерван") {}
};

/// Пустая строка сохраняет предложенное значение.
template<class T> T ask(const char* label, T fallback, double low = -1e100, double high = 1e100) {
    for (;;) {
        std::cout << label << " [" << fallback << "]: ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw InputInterrupted{};
        }
        if (line.empty()) return fallback;
        std::replace(line.begin(), line.end(), ',', '.');
        std::istringstream input(line);
        T value{};
        if (char extra{}; (input >> value) && !(input >> extra) && value >= low && value <= high) {
            return value;
        }
        std::cout << "Проверьте значение и повторите ввод. Enter оставит значение по умолчанию.\n";
    }
}

/// Запрашивает только параметры выбранного объекта.
std::unique_ptr<Model> configure(int id) {
    if (id == 1) {
        const double a1 = ask("a1", 0.5);
        const double a2 = ask("a2", 0.2);
        const double b1 = ask("b1", 0.3);
        const double b2 = ask("b2", 0.1);
        return std::make_unique<LinearModel18>(a1, a2, b1, b2);
    }
    if (id == 2) {
        const double a = ask("a", 0.8);
        const double b = ask("b", 0.2);
        return std::make_unique<NonlinearModel210>(a, b);
    }
    return std::make_unique<DifferentialModel32>(ask("b", 0.5));
}

/// Сохраняет график и открывает его в окне Matplotlib.
void plot() {
    std::cout << std::flush;
#ifdef _WIN32
    const wchar_t* const launcher[] = {
        L"py.exe", L"-3", L"src/plot.py", L"result.csv", L"--open", nullptr
    };
    const wchar_t* const python[] = {
        L"python.exe", L"src/plot.py", L"result.csv", L"--open", nullptr
    };
    auto result = _wspawnvp(_P_WAIT, launcher[0], launcher);
    if (result != 0) {
        result = _wspawnvp(_P_WAIT, python[0], python);
    }
#else
    const auto result = std::system("python3 src/plot.py result.csv --open");
#endif
    if (result != 0) std::cerr << "Проверьте Python и Matplotlib. Таблица сохранена в result.csv.\n";
}

/// Записывает одну строку на каждый выполненный шаг.
void run(const Model& model, const Settings& s, const std::string& path) {
    const auto rows = simulate(model, s);
    std::ofstream out(path);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out << "k,t_s,w_C,y_C,e_C,u,y_next_C,dt_s\n" << std::setprecision(15);
    int k = 0;
    for (const auto& r : rows)
        out << k++ << ',' << r.time << ',' << s.target << ',' << r.y << ','
            << r.error << ',' << r.u << ',' << r.next << ',' << s.dt << '\n';
    if (rows.empty())
        out << "0,0," << s.target << ',' << s.initial << ',' << s.target-s.initial << ",,,0\n";
    out.close();
    if (path != "result.csv") return;
    std::cout << "\nШаг k, время в секундах, задание w, температура y, управление u\n"
              << "      k         t(s)          w(C)       y[k](C)          u[k]     y[k+1](C)\n";
    k = 0;
    for (const auto& r : rows)
        std::cout << std::setw(7) << k++ << std::setw(13) << r.time << std::setw(14) << s.target
                  << std::setw(14) << r.y << std::setw(14) << r.u << std::setw(14) << r.next << '\n';
    if (rows.empty()) std::cout << "Начальная температура уже в допуске. Управление не применялось.\n";
    const double y = rows.empty() ? s.initial : rows.back().next;
    std::cout << path << "   шагов " << k << "   y = " << y << " °C";
    if (s.mode == Mode::Tolerance)
        std::cout << (std::abs(s.target-y) <= s.epsilon ? "   Допуск достигнут" : "   Достигнут лимит шагов");
    std::cout << '\n';
}

/// Создаёт воспроизводимые опыты для графиков и подбора коэффициентов.
void experiments() {
    for (int id : {1,2,3}) {
        auto s = defaults(id);
        s.steps = 1000;
        for (int target : {30,50,80}) {
            s.target = target;
            run(plant(id), s, "doc/m" + std::to_string(id) + "_" + std::to_string(target) + ".csv");
        }
        s.target = 50;
        s.gains.kd = 0;
        run(plant(id), s, "doc/m" + std::to_string(id) + "_PI.csv");
        s.gains.ki = 0;
        run(plant(id), s, "doc/m" + std::to_string(id) + "_P.csv");
    }
}

/// Запуск без параметров открывает меню, --demo повторяет опыты отчёта.
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        namespace fs = std::filesystem;
#ifdef _WIN32
        wchar_t location[32768]{};
        const auto length = GetModuleFileNameW(nullptr, location, 32768);
        const fs::path executable(std::wstring(location, length));
#else
        const auto executable = fs::absolute(argv[0]);
#endif
        if (const auto root = executable.parent_path().parent_path().parent_path();
            fs::exists(root / "src/plot.py")) {
            fs::current_path(root);
        }
        if (argc == 2 && std::string(argv[1]) == "--demo") {
            experiments();
            return 0;
        }
        do {
            std::cout << "\nПИД-регулятор. Enter — оставить значение в скобках.\n"
                         "1. Линейная модель 1.8\n2. Нелинейная модель 2.10\n3. Дифференциальная модель 3.2\n";
            const int id = ask("Выберите модель (1–3)", 1, 1, 3);
            auto s = defaults(id);
            const auto model = configure(id);
            const int mode = ask("Режим (1 — заданное число шагов, 2 — до попадания в допуск)", 1, 1, 2);
            s.target = ask("Задание, °C", s.target);
            s.initial = ask("Начальная температура, °C", s.initial);
            s.dt = ask("Шаг, с (>0)", s.dt, 1e-100);
            if (mode == 2) {
                s.mode = Mode::Tolerance;
                s.epsilon = ask("Допуск, °C (>0)", s.epsilon, 1e-100);
                s.steps = ask("Защитный предел шагов (1–1000000)", 10000, 1, 1000000);
            } else s.steps = ask("Число шагов (1–1000000)", s.steps, 1, 1000000);
            s.gains.kp = ask("Kp", s.gains.kp);
            s.gains.ki = ask("Ki", s.gains.ki);
            s.gains.kd = ask("Kd", s.gains.kd);
            s.limit = ask("Предел |u| (>0)", s.limit, 1e-100);
            run(*model, s, "result.csv");
            plot();
        } while (ask("Ещё один расчёт? (1 — да, 0 — выход)", 0, 0, 1));
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}
