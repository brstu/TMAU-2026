/**
 * @file main.cpp
 * @brief Консольная настройка модели, параметров регулятора и отображение результата.
 */

#include "Model.h"
#include "PIDController.h"
#include "Simulation.h"

#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

/** @brief Считывает целое число с проверкой допустимого диапазона. */
int readInt(const std::string& prompt, int defaultValue, int minValue, int maxValue) {
    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";

        std::string line;
        // Чтение всей строки позволяет отличить корректное число от ввода с посторонними символами.
        std::getline(std::cin, line);

        if (line.empty()) {
            return defaultValue;
        }

        // После преобразования в число проверяется отсутствие лишних символов и допустимость диапазона.
        std::stringstream input(line);
        int value = 0;

        if (char extra = '\0';
            (input >> value) && !(input >> extra) &&
            value >= minValue && value <= maxValue) {
            return value;
        }

        std::cout << "Введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

/** @brief Считывает вещественное число, поддерживая десятичную запятую. */
double readDouble(const std::string& prompt, double defaultValue) {
    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";

        std::string line;
        std::getline(std::cin, line);

        if (line.empty()) {
            return defaultValue;
        }

        // Пользователь может вводить десятичную дробь с точкой или с запятой.
        for (auto& symbol : line) {
            if (symbol == ',') {
                symbol = '.';
            }
        }

        std::stringstream input(line);
        input.imbue(std::locale::classic());

        double value = 0.0;

        if (char extra = '\0';
            (input >> value) && !(input >> extra)) {
            return value;
        }

        std::cout << "Введите корректное число.\n";
    }
}

/** @brief Создаёт выбранную математическую модель варианта 8. */
std::unique_ptr<Model> createModel(int choice, double& deltaT) {
    // Полиморфный интерфейс Model позволяет не менять алгоритм замкнутой симуляции при выборе объекта.
    switch (choice) {
    case 1: {
        std::cout << "Model 1.8: y(t+1)=a1*y(t)+a2*y(t-1)+b1*u(t)+b2*u(t-1)\n";

        const double a1 = readDouble("a1", 0.5);
        const double a2 = readDouble("a2", 0.2);
        const double b1 = readDouble("b1", 0.3);
        const double b2 = readDouble("b2", 0.1);

        return std::make_unique<LinearModel18>(a1, a2, b1, b2);
    }
    case 2: {
        std::cout << "Model 2.10: y(t+1)=a*tanh(y(t))+b*u(t)^3\n";

        const double a = readDouble("a", 0.8);
        const double b = readDouble("b", 0.2);

        return std::make_unique<NonlinearModel210>(a, b);
    }
    default: {
        std::cout << "Model 3.2: dy/dt=b*u(t), метод Эйлера\n";

        const double b = readDouble("b", 0.5);

        while (true) {
            deltaT = readDouble("Шаг интегрирования delta_t", 0.1);

            if (deltaT > 0.0) {
                break;
            }

            std::cout << "Шаг должен быть больше нуля.\n";
        }

        return std::make_unique<DifferentialModel32>(b);
    }
    }
}

/** @brief Выводит табличные результаты моделирования. */
void printTable(const std::vector<SimulationPoint>& points) {
    std::cout << "\n+------+------------+------------+------------+------------+\n"
        << "| tau  | setpoint   | y(tau)     | error      | u(tau)     |\n"
        << "+------+------------+------------+------------+------------+\n";

    std::cout << std::fixed << std::setprecision(5);

    for (const SimulationPoint& point : points) {
        std::cout << "| " << std::setw(4) << point.tau
            << " | " << std::setw(10) << point.setpoint
            << " | " << std::setw(10) << point.output
            << " | " << std::setw(10) << point.error
            << " | " << std::setw(10) << point.control << " |\n";
    }

    std::cout << "+------+------------+------------+------------+------------+\n";
}

/** @brief Запускает Python-скрипт построения графика после сохранения CSV. */
int createPlot(const std::filesystem::path& csvPath,
    const std::filesystem::path& imagePath,
    const std::filesystem::path& scriptPath) {
    // Визуализация вынесена в Python: численные расчёты остаются независимыми от библиотеки графиков.
    std::ostringstream command;

#ifdef _WIN32
    command << "py -3 ";
#else
    command << "python3 ";
#endif

    command << '"' << scriptPath.string() << "\" \""
        << csvPath.string() << "\" --output \""
        << imagePath.string() << '"';

    return std::system(command.str().c_str());
}

/** @brief Точка входа: настройка ПИД-регулятора, моделирование и визуализация. */
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout.imbue(std::locale::classic());

    std::cout << "==============================================\n"
        << "ЛАБОРАТОРНАЯ РАБОТА 3 — ПИД-РЕГУЛЯТОР\n"
        << "Вариант 8\n"
        << "==============================================\n";

    std::cout << "Выберите объект управления:\n"
        << "1. Model 1.8 — линейная\n"
        << "2. Model 2.10 — нелинейная\n"
        << "3. Model 3.2 — дифференциальная\n";

    const int modelChoice = readInt("Модель", 1, 1, 3);

    double deltaT = 0.1;
    auto model = createModel(modelChoice, deltaT);

    std::cout << "\nРежим симуляции:\n"
        << "1. Фиксированное число шагов\n"
        << "2. До достижения заданной точности\n";

    // Конфигурация отделяет пользовательский ввод от реализации разностного цикла.
    SimulationConfig config;
    config.mode = static_cast<SimulationMode>(readInt("Режим", 1, 1, 2));
    config.deltaT = deltaT;
    config.initialValue = readDouble("Начальное значение y(0)", 0.0);
    config.setpoint = readDouble("Заданное значение (уставка)", 1.0);

    if (config.mode == SimulationMode::FixedSteps) {
        config.steps = readInt("Количество шагов", 100, 1, 10000);
    }
    else {
        config.tolerance = readDouble("Допустимая ошибка epsilon", 0.01);
        config.maxSteps = readInt("Максимальное число шагов", 10000, 1, 1000000);
        config.stableSteps = readInt("Число последовательных шагов в допуске", 5, 1, 1000);
    }

    std::cout << "\nНастройка ПИД-регулятора:\n";

    const double kp = readDouble("Kp", 1.0);
    const double ki = readDouble("Ki", 0.1);
    const double kd = readDouble("Kd", 0.01);
    const double minControl = readDouble("Минимальное управляющее воздействие", -5.0);
    const double maxControl = readDouble("Максимальное управляющее воздействие", 5.0);

    // Ошибки численного расчёта и недопустимой конфигурации выводятся как диагностическое сообщение.
    try {
        PIDController controller(kp, ki, kd, minControl, maxControl);
        const auto points = runPIDSimulation(*model, controller, config);

        printTable(points);

        const auto outputDirectory = std::filesystem::current_path();
        const auto csvPath = outputDirectory / "results_pid.csv";
        const auto imagePath = outputDirectory / "results_pid.png";
        const auto scriptPath = std::filesystem::path("src") / "plot.py";

        if (!savePIDCsv(points, model->name(), csvPath.string())) {
            std::cerr << "Не удалось сохранить CSV-файл.\n";
            return 1;
        }

        std::cout << "\nТаблица сохранена: " << csvPath.string() << '\n'
            << "Построение графика переходного процесса...\n";

        if (createPlot(csvPath, imagePath, scriptPath) == 0) {
            std::cout << "График построен и сохранён: " << imagePath.string() << '\n';
        }
        else {
            std::cout << "Не удалось построить график. Установите Matplotlib: "
                << "python -m pip install matplotlib\n";
        }

        std::cout << "\nМоделирование завершено.\n";
    }
    catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
