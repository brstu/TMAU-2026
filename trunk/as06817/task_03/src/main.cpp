#include <cmath>
#include <iomanip>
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
    while (true) {
        std::cout << prompt << " [" << default_value << "]: ";
        std::string line;
        std::getline(std::cin, line);

        if (line.empty()) {
            return default_value;
        }

        std::istringstream stream(line);
        int value = 0;
        char extra = '\0';
        if ((stream >> value) && !(stream >> extra)) {
            return value;
        }
        if (std::cin.eof()) {
            return default_value;
        }
        std::cout << "Некорректное значение. Повторите ввод.\n";
    }
}

// Чтение вещественного числа (запятая заменяется на точку);
// пустая строка — значение по умолчанию.
double read_double(const std::string& prompt, double default_value) {
    while (true) {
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
        double value = 0.0;
        char extra = '\0';
        if ((stream >> value) && !(stream >> extra)) {
            return value;
        }
        if (std::cin.eof()) {
            return default_value;
        }
        std::cout << "Некорректное значение. Повторите ввод.\n";
    }
}

// Полная таблица результатов в том же виде, что и в примере работы.
void print_table(const std::vector<ControllerPoint>& points) {
    const char* border =
        "+------+------------+------------+------------+------------+\n";

    std::cout << "\nРезультаты моделирования\n";
    std::cout << border;
    std::cout << "| шаг  | заданное   | ошибка     | управление | выход      |\n";
    std::cout << border;
    std::cout << std::fixed << std::setprecision(4);

    for (const ControllerPoint& point : points) {
        std::cout << "| " << std::setw(4) << point.tau << " | "
                  << std::setw(10) << point.w << " | "
                  << std::setw(10) << point.e << " | "
                  << std::setw(10) << point.u << " | "
                  << std::setw(10) << point.y << " |\n";
    }
    std::cout << border;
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

// Создание объекта управления варианта 17 с заданной начальной температурой.
std::unique_ptr<Model> select_plant(int type, double initial_y) {
    switch (type) {
    case 2:
        return std::make_unique<NonlinearModel21>(0.5, 0.05, 0.8, 0.2,
                                                  initial_y);
    case 3:
        return std::make_unique<DiffModel35>(1.0, 0.1, initial_y);
    default:
        return std::make_unique<LinearModel17>(0.7, 0.5, 0.2, 0.1,
                                               initial_y);
    }
}

// Интерактивный прогон: ввод параметров, режим симуляции, полная таблица, CSV.
void run_interactive() {
    std::cout << "Выберите объект управления:\n"
              << "1. Model 1.7 — линейная модель\n"
              << "2. Model 2.1 — нелинейная модель\n"
              << "3. Model 3.5 — дифференциальная модель\n";
    const int type = read_int("Номер модели", 1);
    if (type < 1 || type > 3) {
        std::cout << "Неверный номер модели.\n";
        return;
    }

    std::cout << "\nВыберите режим симуляции:\n"
              << "1. Фиксированное число шагов\n"
              << "2. До достижения заданной точности\n";
    const int mode = read_int("Режим", 1);
    if (mode != 1 && mode != 2) {
        std::cout << "Неверный режим симуляции.\n";
        return;
    }

    const double w = read_double("Заданная температура", 30.0);
    const double initial_y = read_double("Начальная температура", 0.0);
    const double dt = read_double("Шаг времени dt", 1.0);

    int steps = 80;
    double eps = 0.5;
    int max_steps = 10000;
    if (mode == 2) {
        eps = read_double("Допустимая ошибка epsilon", 0.5);
        max_steps = read_int("Максимальное число шагов", 10000);
    } else {
        steps = read_int("Количество шагов n", 80);
    }

    std::cout << "\nПараметры ПИД-регулятора:\n";
    const double kp = read_double("Коэффициент Kp", 1.0);
    const double ki = read_double("Коэффициент Ki", 0.2);
    const double kd = read_double("Коэффициент Kd", 0.3);
    const double u_min = read_double("Нижняя граница управления u_min", -100.0);
    const double u_max = read_double("Верхняя граница управления u_max", 100.0);

    if (dt <= 0.0 || kp < 0.0 || ki < 0.0 || kd < 0.0 ||
        u_min >= u_max || eps <= 0.0 || steps <= 0 || max_steps <= 0) {
        std::cout << "Некорректные параметры. Проверьте введённые значения.\n";
        return;
    }

    auto plant = select_plant(type, initial_y);
    PidController pid(kp, ki, kd, dt, u_min, u_max);
    ControlSystem system(*plant, pid);

    std::vector<ControllerPoint> points;
    if (mode == 1) {
        points = run_fixed_steps(system, w, steps);
    } else {
        points = run_until_steady(system, w, eps, 3, max_steps);
    }

    if (points.empty()) {
        std::cout << "Результаты отсутствуют.\n";
        return;
    }

    std::cout << "\nОбъект: " << plant->name() << '\n';
    std::cout << "Заданная температура: " << w << '\n';
    std::cout << "Начальная температура: " << initial_y << '\n';
    print_table(points);
    print_summary(points, w);

    if (write_csv("results.csv", points)) {
        std::cout << "\nРезультаты сохранены в results.csv\n";
    } else {
        std::cout << "\nНе удалось сохранить results.csv\n";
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
