#include "Models.hpp"
#include "PIDController.hpp"
#include "Simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
class CsvFileError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class SimulationResultError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

double readDouble(const std::string& prompt, double def,
                  double minValue, double maxValue) {
    for (;;) {
        const std::string line = readLine(
            prompt + " [" + std::to_string(def) + "]: ");
        if (line.empty()) return def;

        std::istringstream input(line);
        double value{};
        if (char extra{}; !(input >> value) || (input >> extra) ||
            !std::isfinite(value) || value < minValue || value > maxValue) {
            std::cout << "Ошибка: введите число в диапазоне от "
                      << minValue << " до " << maxValue << ".\n";
            continue;
        }
        return value;
    }
}

int readInt(const std::string& prompt, int def, int minValue, int maxValue) {
    for (;;) {
        const std::string line = readLine(
            prompt + " [" + std::to_string(def) + "]: ");
        if (line.empty()) return def;

        std::istringstream input(line);
        int value{};
        if (char extra{}; !(input >> value) || (input >> extra) ||
            value < minValue || value > maxValue) {
            std::cout << "Ошибка: введите целое число от "
                      << minValue << " до " << maxValue << ".\n";
            continue;
        }
        return value;
    }
}

void saveCsv(const std::vector<Sample>& data, const std::string& path) {
    std::ofstream f(path);
    if (!f) throw CsvFileError("Не удалось создать CSV-файл: " + path);

    f << "k,time,setpoint,output,error,control\n" << std::setprecision(12);
    for (const auto& s : data)
        f << s.k << ',' << s.time << ',' << s.setpoint << ','
          << s.output << ',' << s.error << ',' << s.control << '\n';

    if (!f) throw CsvFileError("Ошибка записи CSV-файла.");
}
}

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");
#endif
    try {
        std::cout << "Лабораторная работа №3. ПИД-регулятор. Вариант 6\n";
        std::cout << "Объект: 1 - Model 1.6, 2 - Model 2.8, 3 - Model 3.10\n";
        const int choice = readInt("Выбор объекта", 3, 1, 3);

        std::unique_ptr<IPlant> plant;
        if (choice == 1) plant = std::make_unique<ThirdOrderLinear>();
        else if (choice == 2) plant = std::make_unique<LogisticMap>();
        else plant = std::make_unique<OffsetODE>();

        std::cout << "\nРежим: 1 - фиксированное число шагов, 2 - до установления\n";
        const int mode = readInt("Выбор режима", 1, 1, 2);

        SimulationConfig cfg;
        cfg.setpoint = readDouble("Заданное значение (температура)", 1.0, -1000.0, 1000.0);
        cfg.disturbance = readDouble("Постоянное возмущение", 0.0, -1000.0, 1000.0);
        cfg.dt = readDouble("Шаг времени dt", 0.01, 0.000001, 10.0);
        cfg.steps = static_cast<std::size_t>(
            readInt("Число шагов", 500, 1, 100000));
        cfg.stopOnTolerance = (mode == 2);
        cfg.tolerance = readDouble("Допуск epsilon", 0.01, 0.000000001, 1000.0);
        cfg.maxSteps = static_cast<std::size_t>(
            readInt("Максимум шагов для режима 2", 10000, 1, 1000000));

        const double kp = readDouble("Kp", 2.0, 0.0, 1000.0);
        const double ki = readDouble("Ki", 0.5, 0.0, 1000.0);
        const double kd = readDouble("Kd", 0.02, 0.0, 1000.0);
        const double umin = readDouble("Минимум управления", -100.0, -1000000.0, 1000000.0);
        double umax;
        for (;;) {
            umax = readDouble("Максимум управления", 100.0, -1000000.0, 1000000.0);
            if (umax > umin) break;
            std::cout << "Ошибка: максимум управления должен быть больше минимума ("
                      << umin << "). Повторите ввод.\n";
        }

        PIDController pid(kp, ki, kd, cfg.dt, umin, umax);
        Simulation sim(*plant, pid);
        const auto data = sim.run(cfg);

        if (data.empty()) throw SimulationResultError("Симуляция не вернула результатов.");

        std::cout << "\nОбъект: " << plant->name() << "\n";
        std::cout << std::setw(6) << "k" << std::setw(12) << "time"
                  << std::setw(14) << "w" << std::setw(14) << "y"
                  << std::setw(14) << "e" << std::setw(14) << "u\n";
        for (const auto& s : data)
            std::cout << std::setw(6) << s.k << std::setw(12) << s.time
                      << std::setw(14) << s.setpoint << std::setw(14) << s.output
                      << std::setw(14) << s.error << std::setw(14) << s.control << '\n';

        const std::string csv = "pid_result.csv";
        saveCsv(data, csv);
        std::cout << "\nРезультаты сохранены в " << csv
                  << " (" << data.size() << " строк).\n";
        std::cout << "Последняя ошибка: " << data.back().error << '\n';

#ifdef _WIN32
        std::cout << "\nПостроение графика...\n";
        const int plotResult = system("py -3 render_plot.py pid_result.csv");
#else
        const int plotResult = system("python3 render_plot.py pid_result.csv");
#endif
        if (plotResult == 0)
            std::cout << "График сохранен в pid_result.png. Закройте окно графика для завершения программы.\n";
        else
            std::cout << "Не удалось открыть график. Проверьте Python и установку matplotlib.\n"
                      << "CSV с результатами сохранен: " << csv << '\n';
    }
    catch (const std::exception& e) {
        std::cerr << "\nОшибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
}