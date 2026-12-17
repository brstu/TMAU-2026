#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>


#include "CsvWriter.h"
#include "CubicDiffModel.h"
#include "LinearModel18.h"
#include "SaturationModel.h"
#include "SignalGenerator.h"
#include "Simulator.h"
#include "StabilityAnalyzer.h"

namespace {

/// Прочитать строку; пустой ввод означает значение по умолчанию.
std::string readLine(const std::string& prompt, const std::string& fallback) {
    std::cout << prompt << " [" << fallback << "]: ";
    std::string line;
    std::getline(std::cin, line);
    if (line.empty()) {
        return fallback;
    }
    return line;
}

/// Разобрать число с плавающей точкой без исключений.
std::optional<double> parseDouble(const std::string& text) {
    if (text.empty()) {
        return std::nullopt;
    }

    errno = 0;
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (errno == ERANGE || end == text.c_str() || *end != '\0') {
        return std::nullopt;
    }

    return value;
}

/// Разобрать целое число без исключений.
std::optional<long long> parseInteger(const std::string& text) {
    if (text.empty()) {
        return std::nullopt;
    }

    errno = 0;
    char* end = nullptr;
    const long long value = std::strtoll(text.c_str(), &end, 10);
    if (errno == ERANGE || end == text.c_str() || *end != '\0') {
        return std::nullopt;
    }

    return value;
}

/// Прочитать число с плавающей точкой (по умолчанию - fallback).
double readDouble(const std::string& prompt, double fallback) {
    while (true) {
        const std::string line = readLine(prompt, std::to_string(fallback));
        if (const auto value = parseDouble(line); value.has_value()) {
            return *value;
        }
        std::cout << "Ошибка: введите корректное число.\n";
    }
}

/// Прочитать целое число в диапазоне [low, high].
int readChoice(const std::string& prompt, int fallback, int low, int high) {
    while (true) {
        const std::string line = readLine(prompt, std::to_string(fallback));
        const auto value = parseInteger(line);
        if (!value.has_value()) {
            std::cout << "Ошибка: введите целое число.\n";
            continue;
        }
        if (*value < low || *value > high) {
            std::cout << "Ошибка: допустимы значения от " << low << " до " << high << ".\n";
            continue;
        }
        return static_cast<int>(*value);
    }
}

std::size_t readSteps() {
    while (true) {
        const std::string line = readLine("Количество шагов моделирования n", "20");
        const auto value = parseInteger(line);
        if (!value.has_value()) {
            std::cout << "Ошибка: введите целое число.\n";
            continue;
        }
        if (*value < 0) {
            std::cout << "Ошибка: количество шагов не может быть отрицательным.\n";
            continue;
        }
        return static_cast<std::size_t>(*value);
    }
}

void printSampleTable(const std::vector<Sample>& samples) {
    std::cout << '\n'
              << std::setw(6) << "tau" << std::setw(16) << "u" << std::setw(16) << "y" << '\n'
              << std::string(38, '-') << '\n';
    std::cout << std::fixed << std::setprecision(4);
    for (const Sample& sample : samples) {
        std::cout << std::setw(6) << sample.tau << std::setw(16) << sample.u << std::setw(16)
                  << sample.y << '\n';
    }
}

std::unique_ptr<IModel> createModel(int choice) {
    switch (choice) {
    case 1: {
        std::cout << "\n-- Линейная модель 1.8 --\n";
        const double a1 = readDouble("a1", 0.6);
        const double a2 = readDouble("a2", -0.25);
        const double b1 = readDouble("b1", 0.4);
        const double b2 = readDouble("b2", 0.15);
        return std::make_unique<LinearModel18>(a1, a2, b1, b2);
    }
    case 2: {
        std::cout << "\n-- Нелинейная модель с насыщением --\n";
        const double a = readDouble("a", 0.7);
        const double b = readDouble("b", 1.0);
        const double uMin = readDouble("uMin", -1.5);
        const double uMax = readDouble("uMax", 1.5);
        return std::make_unique<SaturationModel>(a, b, uMin, uMax);
    }
    default: {
        std::cout << "\n-- Дифференциальная модель 3.6 --\n";
        const double a = readDouble("a", -0.05);
        const double b = readDouble("b", 0.8);
        const double dt = readDouble("dt", 0.1);
        return std::make_unique<CubicDiffModel>(a, b, dt);
    }
    }
}

}  // namespace

int main() {
    std::cout << "=========================================\n"
                 "  Лабораторная работа №2: моделирование  \n"
                 "  и анализ устойчивости (Google Test)    \n"
                 "=========================================\n\n";

    const int signalChoice = readChoice(
        "Тип сигнала: 1 - ступенчатый, 2 - импульсный, 3 - гармонический", 1, 1, 3);
    const auto signal = static_cast<SignalType>(signalChoice);

    const int modelChoice = readChoice(
        "Тип модели: 1 - линейная (1.8), 2 - нелинейная (sat), 3 - дифф. уравнение (3.6)",
        1, 1, 3);

    std::unique_ptr<IModel> model = createModel(modelChoice);

    const double y0 = readDouble("\nНачальное значение y0", 0.0);
    const std::size_t steps = readSteps();

    const StabilityReport report = StabilityAnalyzer::analyze(*model);

    std::cout << "\n===== Проверка устойчивости до моделирования =====\n";
    std::cout << StabilityAnalyzer::buildWarning(*model, report);

    Simulator simulator(*model, signal, y0);
    const std::vector<Sample> samples = simulator.run(steps);

    std::cout << "\n===== Результаты моделирования =====\n";
    std::cout << "Модель: " << model->title() << '\n';
    std::cout << "Сигнал: " << SignalGenerator::title(signal) << '\n';
    printSampleTable(samples);

    if (const std::string path = "result_data.csv"; CsvWriter::write(path, samples)) {
        std::cout << "\nТаблица сохранена в " << path << '\n';
    } else {
        std::cerr << "\nНе удалось записать файл " << path << '\n';
    }

    return 0;
}
