
#include "simulator.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>

SimulationResult Simulator::run(const DynamicModel& model,
    const InputSignal& signal,
    int steps,
    double initialValue) const {
    if (steps < 1) {
        throw std::invalid_argument("Количество шагов должно быть положительным.");
    }

    if (!std::isfinite(initialValue)) {
        throw std::invalid_argument("Начальное значение должно быть конечным числом.");
    }

    SimulationResult result;

    result.input.reserve(static_cast<std::size_t>(steps));
    result.output.reserve(static_cast<std::size_t>(steps) + 1);

    std::vector<double> yHistory;
    std::vector<double> uHistory;

    yHistory.reserve(static_cast<std::size_t>(steps) + 1);
    uHistory.reserve(static_cast<std::size_t>(steps));

    yHistory.push_back(initialValue);
    result.output.push_back(initialValue);

    for (int i = 0; i < steps; ++i) {
        const double inputValue = signal.value(i);

        if (!std::isfinite(inputValue)) {
            throw SimulationException("Входной сигнал вернул некорректное значение.");
        }

        uHistory.push_back(inputValue);

        const double nextValue = model.calculateNext(i, yHistory, uHistory);

        if (!std::isfinite(nextValue)) {
            throw SimulationException("Модель вернула некорректное значение.");
        }

        result.input.push_back(inputValue);
        result.output.push_back(nextValue);
        yHistory.push_back(nextValue);
    }

    return result;
}

void Simulator::printTable(const SimulationResult& result) const {
    std::cout << "\nТаблица результатов моделирования:\n";

    std::cout << std::setw(10) << "Шаг"
        << std::setw(15) << "Вход"
        << std::setw(15) << "Выход" << '\n';

    std::cout << std::fixed << std::setprecision(4);

    for (std::size_t i = 0; i < result.output.size(); ++i) {
        std::cout << std::setw(10) << i;

        if (i < result.input.size()) {
            std::cout << std::setw(15) << result.input[i];
        }
        else {
            std::cout << std::setw(15) << "-";
        }

        std::cout << std::setw(15) << result.output[i] << '\n';
    }
}

void Simulator::saveCsv(const std::filesystem::path& file,
    const DynamicModel& model,
    const InputSignal& signal,
    const SimulationResult& result) const {
    if (file.has_parent_path()) {
        std::filesystem::create_directories(file.parent_path());
    }

    std::ofstream outputFile(file);

    if (!outputFile.is_open()) {
        throw SimulationException("Не удалось открыть CSV-файл для записи.");
    }

    outputFile.imbue(std::locale::classic());
    outputFile << "tau,u,y,model_code,model_name,signal_name\n";
    outputFile << std::fixed << std::setprecision(6);

    const std::size_t count = std::min(
        result.input.size(),
        result.output.empty() ? 0 : result.output.size() - 1
    );

    for (std::size_t i = 0; i < count; ++i) {
        outputFile << i << ','
            << result.input[i] << ','
            << result.output[i + 1] << ','
            << model.number() << ','
            << model.name() << ','
            << signal.title() << '\n';
    }

    if (!outputFile) {
        throw SimulationException("Ошибка при записи CSV-файла.");
    }
}
