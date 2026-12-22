
#include "csv_writer.h"
#include "model.h"
#include "pid_controller.h"
#include "simulator.h"
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>

template <typename T>
T readValue(const std::string& prompt, const T& defaultValue) {
    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";

        std::string line;
        std::getline(std::cin, line);

        if (line.empty()) {
            return defaultValue;
        }

        std::istringstream input(line);
        T value{};

        if (char extra; (input >> value) && !(input >> extra)) {
            return value;
        }

        std::cout << "Некорректное значение. Повторите ввод.\n";
    }
}

int main() {
    std::cout << "Выберите объект управления:\n"
        << "1. Model 1.2 — линейная модель с задержкой\n"
        << "2. Model 2.6 — нелинейная полиномиальная модель\n"
        << "3. Model 3.10 — дифференциальная модель\n";

    const int choice = readValue<int>("Номер модели", 1);

    std::unique_ptr<Model> model;

    if (choice == 1) {
        model = std::make_unique<LinearModel12>(0.8, 0.2, 1);
    }
    else if (choice == 2) {
        model = std::make_unique<NonlinearModel26>(0.000001, 0.1, 0.01);
    }
    else if (choice == 3) {
        model = std::make_unique<DifferentialModel310>(0.5, 0.2);
    }
    else {
        std::cout << "Неверный номер модели.\n";
        return 1;
    }

    std::cout << "\nВыберите режим симуляции:\n"
        << "1. Фиксированное число шагов\n"
        << "2. До достижения заданной точности\n";

    const int mode = readValue<int>("Режим", 1);

    SimulationOptions options;

    if (mode != 1 && mode != 2) {
        std::cout << "Неверный режим симуляции.\n";
        return 1;
    }

    options.stopOnTolerance = mode == 2;

    options.setpoint = readValue<double>("Заданная температура", 20.0);
    options.initialY = readValue<double>("Начальная температура", 0.0);
    options.dt = readValue<double>("Шаг времени dt", 0.1);

    if (options.stopOnTolerance) {
        options.tolerance = readValue<double>("Допустимая ошибка epsilon", 0.01);
        options.maximumSteps = readValue<std::size_t>(
            "Максимальное число шагов", 10000
        );
    }
    else {
        options.steps = readValue<std::size_t>("Количество шагов n", 100);
    }

    PidParameters parameters;

    std::cout << "\nПараметры ПИД-регулятора:\n";

    parameters.kp = readValue<double>("Коэффициент Kp", 1.0);
    parameters.ki = readValue<double>("Коэффициент Ki", 0.1);
    parameters.kd = readValue<double>("Коэффициент Kd", 0.0);

    PidController controller(parameters);
    Simulator simulator;

    try {
        const auto samples = simulator.run(*model, controller, options);

        if (samples.empty()) {
            std::cout << "Результаты отсутствуют.\n";
            return 1;
        }

        std::cout << "\nОбъект: " << model->name() << '\n';
        std::cout << "Заданная температура: " << options.setpoint << '\n';
        std::cout << "Начальная температура: " << options.initialY << '\n';

        CsvWriter::print(samples);

        if (CsvWriter::save("results.csv", samples)) {
            std::cout << "\nРезультаты сохранены в results.csv\n";
        }
        else {
            std::cout << "\nНе удалось сохранить results.csv\n";
        }
    }
    catch (const std::exception& e) {
        std::cout << "Ошибка: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
