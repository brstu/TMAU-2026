#include <cmath>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "control_system.hpp"
#include "csv_writer.hpp"
#include "diff_model.hpp"
#include "linear_model.hpp"
#include "nonlinear_model.hpp"
#include "pid.hpp"

namespace {

// Чтение целого числа; пустая строка — значение по умолчанию.
int read_int(const std::string& prompt, int default_value) {
    std::cout << prompt << " [" << default_value << "]: ";
    std::string line;
    std::getline(std::cin, line);

    if (line.empty()) {
        return default_value;
    }

    std::istringstream stream(line);
    if (int value; stream >> value) {
        return value;
    }
    return default_value;
}

// Чтение вещественного числа (запятая заменяется на точку);
// пустая строка — значение по умолчанию.
double read_double(const std::string& prompt, double default_value) {
    std::cout << prompt << " [" << default_value << "]: ";
    std::string line;
    std::getline(std::cin, line);

    if (line.empty()) {
        return default_value;
    }

    for (char& symbol : line) {
        if (symbol == ',') {
            symbol = '.';
        }
    }

    std::istringstream stream(line);
    if (double value; stream >> value) {
        return value;
    }
    return default_value;
}

// Табличный вывод процесса: первые 10 строк, многоточие и последняя строка.
void print_table(const std::vector<ControllerPoint>& points) {
    std::cout << "tau\t| w\t| e\t\t| u\t\t| y\n";
    std::cout << "--------------------------------------------------\n";

    const std::size_t count = points.size();
    for (std::size_t i = 0; i < count; ++i) {
        const bool visible = i < 10 || i + 1 == count;
        if (visible) {
            std::cout << points[i].tau << "\t| " << points[i].w << "\t| "
                      << points[i].e << "\t| " << points[i].u << "\t| "
                      << points[i].y << '\n';
        } else if (i == 10) {
            std::cout << "...\t| ...\t| ...\t| ...\t| ...\n";
        }
    }
}

// Итоги прогона: число тактов, конечная ошибка, перерегулирование.
void print_summary(const std::vector<ControllerPoint>& points, double w) {
    double y_max = points.front().y;
    for (const ControllerPoint& point : points) {
        if (point.y > y_max) {
            y_max = point.y;
        }
    }

    const ControllerPoint& last = points.back();
    std::cout << "Тактов: " << points.size()
              << ", конечная |e|: " << std::abs(last.e);

    if (y_max > w && w != 0.0) {
        std::cout << ", перерегулирование: " << (y_max - w) / w * 100.0 << '%';
    }
    std::cout << '\n';
}

// Выбор объекта управления; коэффициенты — с вводом по умолчанию
// (значения варианта 17 из ЛР №1).
std::unique_ptr<Model> select_plant() {
    std::cout << "\nОбъект управления:\n"
              << "  1 — линейная модель 1.7\n"
              << "  2 — нелинейная модель 2.1\n"
              << "  3 — дифференциальное уравнение 3.5\n";
    const int type = read_int("Выбор", 1);

    switch (type) {
    case 2: {
        const double a = read_double("Коэффициент a", 0.5);
        const double b = read_double("Коэффициент b", 0.05);
        const double c = read_double("Коэффициент c", 0.8);
        const double d = read_double("Коэффициент d", 0.2);
        return std::make_unique<NonlinearModel21>(a, b, c, d);
    }
    case 3: {
        const double b = read_double("Коэффициент b", 1.0);
        const double dt = read_double("Шаг интегрирования dt", 0.1);
        return std::make_unique<DiffModel35>(b, dt);
    }
    default: {
        const double a = read_double("Коэффициент a", 0.7);
        const double b1 = read_double("Коэффициент b1", 0.5);
        const double b2 = read_double("Коэффициент b2", 0.2);
        const double b3 = read_double("Коэффициент b3", 0.1);
        return std::make_unique<LinearModel17>(a, b1, b2, b3);
    }
    }
}

// Интерактивный прогон: настройка регулятора, режим симуляции, таблица, CSV.
void run_interactive() {
    auto plant = select_plant();

    const double w = read_double("Задание w (температура)", 30.0);
    const double kp = read_double("Kp", 1.0);
    const double ki = read_double("Ki", 0.2);
    const double kd = read_double("Kd", 0.3);
    const double u_min = read_double("Предел актуатора u_min", -100.0);
    const double u_max = read_double("Предел актуатора u_max", 100.0);

    PidController pid(kp, ki, kd, 1.0, u_min, u_max);
    ControlSystem system(*plant, pid);

    std::vector<ControllerPoint> points;
    std::cout << "\nРежим симуляции:\n  1 — А: фиксированное число тактов\n"
              << "  2 — Б: до установившегося режима (|e| < eps)\n";

    if (const int mode = read_int("Выбор", 2); mode == 1) {
        const int n = read_int("Число тактов n", 80);
        points = run_fixed_steps(system, w, n);
    } else {
        const double eps = read_double("Точность eps", 0.5);
        const int window = read_int("Тактов подряд ниже eps", 3);
        const int max_steps = read_int("Ограничение тактов", 10000);
        points = run_until_steady(system, w, eps, window, max_steps);
    }

    std::cout << '\n';
    print_table(points);
    print_summary(points, w);

    if (write_csv("task03_result.csv", points)) {
        std::cout << "Данные сохранены в файл task03_result.csv\n";
    }
}

/// Сценарий демо-прогона: объект, задание, настройки регулятора, режим.
struct DemoScenario {
    const char* csv;  ///< имя CSV-файла результата
    int plant;        ///< объект: 1 — 1.7, 2 — 2.1, 3 — 3.5
    double w;         ///< задающее воздействие
    double kp;        ///< коэффициент Kp
    double ki;        ///< коэффициент Ki
    double kd;        ///< коэффициент Kd
    int steps;        ///< режим А: число тактов (0 — не используется)
    double eps;       ///< режим Б: точность (< 0 — режим А)
};

std::unique_ptr<Model> make_demo_plant(int plant) {
    switch (plant) {
    case 2:
        return std::make_unique<NonlinearModel21>();
    case 3:
        return std::make_unique<DiffModel35>();
    default:
        return std::make_unique<LinearModel17>();
    }
}

// Прогон одного сценария с записью CSV и кратким итогом в консоль.
void run_demo_scenario(const DemoScenario& scenario) {
    auto plant = make_demo_plant(scenario.plant);

    const double u_max = scenario.plant == 1 ? 100.0 : 10.0;
    PidController pid(scenario.kp, scenario.ki, scenario.kd, 1.0, -u_max,
                      u_max);
    ControlSystem system(*plant, pid);

    std::vector<ControllerPoint> points;
    if (scenario.eps < 0.0) {
        points = run_fixed_steps(system, scenario.w, scenario.steps);
    } else {
        points = run_until_steady(system, scenario.w, scenario.eps);
    }

    write_csv(scenario.csv, points);

    const ControllerPoint& last = points.back();
    std::cout << scenario.csv << ": " << points.size()
              << " тактов, y_end = " << last.y << ", |e_end| = "
              << std::abs(last.e) << '\n';
}

// Демонстрационный прогон всех сценариев отчёта (без интерактива):
// последовательная настройка регулятора, разные задания, оба режима,
// все три объекта. Результаты — CSV-файлы для построения графиков.
void run_demo() {
    std::cout << "Демо-прогон ЛР3 (as06817, вариант 17): сценарии отчёта\n\n";

    const std::vector<DemoScenario> scenarios = {
        // Последовательная настройка на линейной модели 1.7, w = 30.
        {"task03_tune1_p.csv", 1, 30.0, 0.5, 0.0, 0.0, 80, -1.0},
        {"task03_tune2_p.csv", 1, 30.0, 2.0, 0.0, 0.0, 80, -1.0},
        {"task03_tune3_pi.csv", 1, 30.0, 0.8, 0.15, 0.0, 80, -1.0},
        {"task03_tune4_pid.csv", 1, 30.0, 1.0, 0.2, 0.3, 80, -1.0},
        // Итоговые настройки при разных задаваемых температурах.
        {"task03_set30.csv", 1, 30.0, 1.0, 0.2, 0.3, 80, -1.0},
        {"task03_set60.csv", 1, 60.0, 1.0, 0.2, 0.3, 80, -1.0},
        {"task03_set90.csv", 1, 90.0, 1.0, 0.2, 0.3, 80, -1.0},
        // Режим Б: разные точности и задания.
        {"task03_modeb30_eps05.csv", 1, 30.0, 1.0, 0.2, 0.3, 0, 0.5},
        {"task03_modeb30_eps01.csv", 1, 30.0, 1.0, 0.2, 0.3, 0, 0.1},
        {"task03_modeb30_eps005.csv", 1, 30.0, 1.0, 0.2, 0.3, 0, 0.05},
        {"task03_modeb60.csv", 1, 60.0, 1.0, 0.2, 0.3, 0, 0.5},
        {"task03_modeb90.csv", 1, 90.0, 1.0, 0.2, 0.3, 0, 0.5},
        // Настройка на нелинейной модели 2.1 (w = 5).
        {"task03_m2_p.csv", 2, 5.0, 1.0, 0.0, 0.0, 80, -1.0},
        {"task03_m2_pi.csv", 2, 5.0, 0.8, 0.2, 0.0, 80, -1.0},
        {"task03_m2_pid.csv", 2, 5.0, 1.0, 0.3, 0.1, 80, -1.0},
        // Настройка на уравнении 3.5 (w = 1.0).
        {"task03_m3_p1.csv", 3, 1.0, 1.0, 0.0, 0.0, 160, -1.0},
        {"task03_m3_pi.csv", 3, 1.0, 1.0, 0.1, 0.0, 160, -1.0},
        {"task03_m3_p2.csv", 3, 1.0, 2.5, 0.0, 0.0, 160, -1.0},
    };

    for (const DemoScenario& scenario : scenarios) {
        run_demo_scenario(scenario);
    }

    // Реакция объектов без регулятора: постоянное управление того же
    // порядка, что и установившееся управление замкнутого контура.
    struct OpenScenario {
        const char* csv;  ///< имя CSV-файла результата
        int plant;        ///< объект: 1 — 1.7, 2 — 2.1, 3 — 3.5
        double u;         ///< постоянное управляющее воздействие
        int steps;        ///< число тактов
    };

    const std::vector<OpenScenario> open_scenarios = {
        {"task03_open_linear.csv", 1, 11.25, 80},
        {"task03_open_m2.csv", 2, 3.0, 80},
        {"task03_open_m3.csv", 3, 0.0625, 160},
    };

    std::cout << '\n';
    for (const OpenScenario& scenario : open_scenarios) {
        auto plant = make_demo_plant(scenario.plant);
        const std::vector<SimulationPoint> points =
            run_open_loop(*plant, scenario.u, scenario.steps);
        write_csv(scenario.csv, points);
        std::cout << scenario.csv << ": " << points.size()
                  << " тактов, y_end = " << points.back().y << '\n';
    }
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    if (argc > 1 && std::string(argv[1]) == "--demo") {
        run_demo();
        return 0;
    }

    run_interactive();
    return 0;
}
