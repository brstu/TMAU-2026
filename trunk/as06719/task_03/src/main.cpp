#include <iostream>
#include <fstream>
#include <memory>
#include <string>
#include <sstream>
#include <clocale>
#include <exception>
#include <iomanip>

#include "Model.h"
#include "PIDController.h"
#include "Simulation.h"

/**
 * @brief Считывает вещественное число из консоли.
 *
 * Поддерживает ввод десятичной дроби с точкой или запятой.
 * При пустом или некорректном вводе возвращает значение по умолчанию.
 *
 * @param prompt Текст приглашения для ввода.
 * @param defaultValue Значение по умолчанию.
 * @return Считанное число.
 */
double readDouble(const std::string& prompt, double defaultValue)
{
    std::string input;

    std::cout << prompt << " (" << defaultValue << "): ";
    std::getline(std::cin, input);

    if (input.empty()) return defaultValue;

    for (char& c : input) {
        if (c == ',') c = '.';
    }

    std::stringstream ss(input);
    double value;
    char extra;

    if (!(ss >> value) || (ss >> extra)) {
        std::cout << "Некорректный ввод. Используется значение по умолчанию.\n";
        return defaultValue;
    }

    return value;
}

/**
 * @brief Считывает целое число из консоли.
 *
 * @param prompt Текст приглашения для ввода.
 * @param defaultValue Значение по умолчанию.
 * @return Считанное целое число.
 */
int readInt(const std::string& prompt, int defaultValue)
{
    std::string input;

    std::cout << prompt << " (" << defaultValue << "): ";
    std::getline(std::cin, input);

    if (input.empty()) return defaultValue;

    std::stringstream ss(input);
    int value;
    char extra;

    if (!(ss >> value) || (ss >> extra)) {
        std::cout << "Некорректный ввод. Используется значение по умолчанию.\n";
        return defaultValue;
    }

    return value;
}

/**
 * @brief Главная функция программы.
 *
 * Выполняет выбор модели объекта управления, настройку PID-регулятора,
 * выбор режима моделирования и сохранение результатов в CSV.
 *
 * Выходная переменная y интерпретируется как температура в градусах Цельсия.
 * Управляющее воздействие u не является температурой и указывается
 * в условных единицах.
 *
 * @return 0 при успешном завершении, 1 при ошибке.
 */
int main()
{
    setlocale(LC_ALL, ".UTF-8");
    std::cout << std::fixed << std::setprecision(6);

    std::cout << "====================================================\n";
    std::cout << "       СИСТЕМА АВТОМАТИЧЕСКОГО УПРАВЛЕНИЯ\n";
    std::cout << "                  PID-РЕГУЛЯТОР\n";
    std::cout << "====================================================\n\n";

    std::cout << "Выходная переменная: температура, градусы Цельсия.\n";
    std::cout << "Управляющее воздействие: условные единицы.\n\n";

    int modelChoice = readInt(
        "Выберите модель: 1 - Model 1.10, 2 - Model 2.2, 3 - Model 3.4",
        1
    );

    if (modelChoice < 1 || modelChoice > 3) {
        std::cout << "Ошибка: неизвестная модель.\n";
        return 1;
    }

    std::unique_ptr<Model> model;
    std::unique_ptr<Model> openLoopModel;

    std::string modelName;
    std::string modelParameters;
    double initialValue = 0.0;

    switch (modelChoice) {

    case 1: {
        std::cout << "\n--- Параметры модели 1.10 ---\n";

        double a1 = readDouble("Введите a1", 0.5);
        double b1 = readDouble("Введите b1", 0.3);
        double b2 = readDouble("Введите b2", 0.1);

        initialValue = readDouble(
            "Начальная температура, °C", 0.0
        );

        model = std::make_unique<Model110>(a1, b1, b2);
        openLoopModel = std::make_unique<Model110>(a1, b1, b2);

        modelName = "Model 1.10";

        std::ostringstream parameters;
        parameters << "a1=" << a1
                   << ", b1=" << b1
                   << ", b2=" << b2;

        modelParameters = parameters.str();
        break;
    }

    case 2: {
        std::cout << "\n--- Параметры модели 2.2 ---\n";

        double a = readDouble("Введите a", 0.5);
        double b = readDouble("Введите b", 0.3);
        double uMin = readDouble("Введите Umin", -100.0);
        double uMax = readDouble("Введите Umax", 100.0);

        if (uMin > uMax) {
            std::cout << "Ошибка: Umin не может быть больше Umax.\n";
            return 1;
        }

        initialValue = readDouble(
            "Начальная температура, °C", 0.0
        );

        model = std::make_unique<Model22>(a, b, uMin, uMax);
        openLoopModel = std::make_unique<Model22>(a, b, uMin, uMax);

        modelName = "Model 2.2";

        std::ostringstream parameters;
        parameters << "a=" << a
                   << ", b=" << b
                   << ", Umin=" << uMin
                   << ", Umax=" << uMax;

        modelParameters = parameters.str();
        break;
    }

    case 3: {
        std::cout << "\n--- Параметры модели 3.4 ---\n";

        double a = readDouble("Введите a", 0.1);

        initialValue = readDouble(
            "Начальная температура, °C", 0.0
        );

        std::cout
            << "\nВнимание: модель 3.4 не зависит от управляющего "
            << "сигнала PID.\n";

        model = std::make_unique<Model34>(a);
        openLoopModel = std::make_unique<Model34>(a);

        modelName = "Model 3.4";

        std::ostringstream parameters;
        parameters << "a=" << a;

        modelParameters = parameters.str();
        break;
    }

    }

    double setpoint = readDouble(
        "\nВведите заданную температуру, °C", 30.0
    );

    std::cout << "\n--- Параметры PID-регулятора ---\n";

    double Kp = readDouble("Введите Kp", 0.5);
    double Ki = readDouble("Введите Ki", 0.1);
    double Kd = readDouble("Введите Kd", 0.01);
    double dt = readDouble("Введите шаг времени dt, с", 1.0);

    if (dt <= 0.0) {
        std::cout << "Ошибка: шаг времени должен быть положительным.\n";
        return 1;
    }

    double controlMin = readDouble(
        "Минимальное управляющее воздействие", -100.0
    );

    double controlMax = readDouble(
        "Максимальное управляющее воздействие", 100.0
    );

    if (controlMin > controlMax) {
        std::cout << "Ошибка: минимальное управление больше максимального.\n";
        return 1;
    }

    std::cout << "\n--- Режим моделирования ---\n";

    int mode = readInt(
        "1 - Фиксированное количество шагов, "
        "2 - До достижения заданной точности",
        1
    );

    if (mode != 1 && mode != 2) {
        std::cout << "Ошибка: неизвестный режим.\n";
        return 1;
    }

    try {
        PIDController pid(
            Kp, Ki, Kd, dt, controlMin, controlMax
        );

        Simulation simulation(
            pid,
            *model,
            *openLoopModel,
            dt
        );

        SimulationResult result;

        if (mode == 1) {
            int steps = readInt(
                "Введите количество шагов моделирования", 100
            );

            if (steps <= 0) {
                std::cout << "Ошибка: количество шагов должно быть положительным.\n";
                return 1;
            }

            result = simulation.runFixed(
                setpoint, steps, initialValue
            );
        }
        else {
            double epsilon = readDouble(
                "Введите допустимую абсолютную ошибку epsilon, °C",
                0.01
            );

            int maxSteps = readInt(
                "Введите максимальное количество шагов", 1000
            );

            if (epsilon <= 0.0 || maxSteps <= 0) {
                std::cout << "Ошибка: epsilon и число шагов должны быть положительными.\n";
                return 1;
            }

            result = simulation.runUntil(
                setpoint, epsilon, maxSteps, initialValue
            );
        }

        std::cout << "\n====================================================\n";
        std::cout << "              РЕЗУЛЬТАТЫ МОДЕЛИРОВАНИЯ\n";
        std::cout << "====================================================\n";

        std::cout << "Модель: " << modelName << '\n';
        std::cout << "Параметры модели: " << modelParameters << '\n';

        std::cout << "Коэффициенты PID: "
                  << "Kp=" << Kp
                  << ", Ki=" << Ki
                  << ", Kd=" << Kd << '\n';

        std::cout << "Заданная температура: "
                  << setpoint << " °C\n";

        std::cout << "Шаг времени: " << dt << " с\n\n";

        std::cout << std::left
                  << std::setw(12) << "Время, с"
                  << std::setw(20) << "Уставка, °C"
                  << std::setw(20) << "Температура, °C"
                  << std::setw(20) << "Ошибка, °C"
                  << std::setw(25) << "Управление, отн. ед."
                  << '\n';

        std::ofstream file("results.csv");

        if (!file.is_open()) {
            std::cerr << "Не удалось создать results.csv\n";
            return 1;
        }

        // Названия столбцов сохраняются для совместимости с plot.py.
        file << "Time;Setpoint;Output;OpenLoopOutput;Error;Control;"
            << "Model;ModelParameters;Kp;Ki;Kd;Mode\n";

        for (std::size_t i = 0; i < result.time.size(); ++i) {

            file << result.time[i] << ';'
                 << result.setpoint[i] << ';'
                 << result.output[i] << ';'
                 << result.openLoopOutput[i] << ';'
                 << result.error[i] << ';'
                 << result.control[i] << ';'
                 << modelName << ';'
                 << modelParameters << ';'
                 << Kp << ';'
                 << Ki << ';'
                 << Kd << ';'
                 << mode << '\n';

            std::cout << std::left
                      << std::setw(12) << result.time[i]
                      << std::setw(20) << result.setpoint[i]
                      << std::setw(20) << result.output[i]
                      << std::setw(20) << result.error[i]
                      << std::setw(25) << result.control[i]
                      << '\n';
        }

        file.close();

        std::cout << "\nРезультаты сохранены в results.csv\n";

        std::cout << "Количество выполненных шагов: "
                  << result.time.size() << '\n';

        if (mode == 2) {
            if (result.toleranceReached) {
                std::cout
                    << "Статус: заданная точность достигнута.\n";
            }
            else {
                std::cout
                    << "Статус: достигнут максимальный лимит шагов.\n";
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "\nОшибка: " << e.what() << '\n';
        return 1;
    }

    return 0;
}