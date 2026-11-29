#include <array>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <string>

#include "models.hpp"
#include "output.hpp"
#include "run.hpp"
#include "signals.hpp"

namespace {

std::optional<long> parseInteger(const std::string& text) {
    if (text.empty()) {
        return std::nullopt;
    }

    errno = 0;
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (errno == ERANGE || end == text.c_str() || *end != '\0') {
        return std::nullopt;
    }
    return value;
}

std::optional<double> parseReal(const std::string& text) {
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

/// Спросить строку; пустой ввод означает значение по умолчанию.
std::string ask(const std::string& prompt, const std::string& fallback) {
    std::cout << prompt << " [" << fallback << "]: ";
    std::string line;
    if (!std::getline(std::cin, line) || line.empty()) {
        return fallback;
    }
    return line;
}

int askInteger(const std::string& prompt, int fallback, int from, int to) {
    const std::string line = ask(prompt, std::to_string(fallback));
    if (const auto value = parseInteger(line); value && *value >= from && *value <= to) {
        return static_cast<int>(*value);
    }
    std::cout << "  ! Некорректный ввод, беру " << fallback << '\n';
    return fallback;
}

double askReal(const std::string& prompt, double fallback) {
    const std::string line = ask(prompt, std::to_string(fallback));
    if (const auto value = parseReal(line); value.has_value()) {
        return *value;
    }
    std::cout << "  ! Некорректный ввод, беру " << fallback << '\n';
    return fallback;
}

struct DemoCase {
    const char* file;
    const char* title;
    int model;
    Signal signal;
    int steps;
};

void runDemo() {
    const std::array<DemoCase, 5> cases{{
        {"linear_constant.csv", "Линейная модель 1.8, постоянный сигнал", 1, Signal::Constant, 60},
        {"linear_pulse.csv", "Линейная модель 1.8, импульсный сигнал", 1, Signal::Pulse, 60},
        {"linear_sine.csv", "Линейная модель 1.8, гармонический сигнал", 1, Signal::Sine, 60},
        {"saturated_constant.csv", "Модель с насыщением, постоянный сигнал", 2, Signal::Constant, 60},
        {"cubic_constant.csv", "Кубическая модель 3.6, постоянный сигнал", 3, Signal::Constant, 60},
    }};

    for (const DemoCase& item : cases) {
        std::unique_ptr<Model> model = makeModel(item.model);
        const std::vector<Point> table = simulate(*model, item.signal, item.steps, 0.0);

        std::cout << "== " << item.title << '\n';
        std::cout << "   шагов: " << table.size();
        if (!table.empty()) {
            std::cout << ", y(0) = " << table.front().output << ", y(n-1) = "
                      << table.back().output;
        }
        std::cout << '\n';

        if (saveCsv(item.file, table)) {
            std::cout << "   сохранено: " << item.file << '\n';
        } else {
            std::cerr << "   не удалось записать " << item.file << '\n';
        }
    }

    std::cout << "\nГотово. Графики: python tools/plot_results.py\n";
}

int runInteractive() {
    std::cout << "=============================================\n"
                 "  Лабораторная работа №1: модели объекта     \n"
                 "  (вариант 8: 1.8, насыщение, 3.6)           \n"
                 "=============================================\n\n";

    const int signalNumber =
        askInteger("Сигнал: 1 - постоянный, 2 - импульсный, 3 - гармонический", 1, 1, 3);
    const auto signal = static_cast<Signal>(signalNumber - 1);

    const int modelNumber =
        askInteger("Модель: 1 - линейная 1.8, 2 - с насыщением, 3 - кубическая 3.6", 1, 1, 3);

    const std::unique_ptr<Model> model = makeModel(modelNumber);
    const int steps = askInteger("Количество шагов n", 20, 1, 100000);
    const double y0 = askReal("Начальное значение y0", 0.0);

    const std::vector<Point> table = simulate(*model, signal, steps, y0);

    std::cout << "\nМодель: " << model->label() << '\n';
    std::cout << "Сигнал: " << signalLabel(signal) << "\n\n";
    printTable(std::cout, table);

    if (const std::string path = "result.csv"; saveCsv(path, table)) {
        std::cout << "\nТаблица сохранена в " << path << '\n';
    } else {
        std::cerr << "\nНе удалось создать result.csv\n";
    }

    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        runDemo();
        return 0;
    }
    return runInteractive();
}
