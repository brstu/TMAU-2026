
#include "simulator.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <string>

namespace {

    class SimulationCalculationError : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

    class CsvFileError : public std::runtime_error {
    public:
        using std::runtime_error::runtime_error;
    };

}

SimulationResult Simulator::run(
    const DynamicModel& model,
    const InputSignal& signal,
    int steps,
    double initialValue
) const {
    if (steps < 1)
        throw std::invalid_argument("Количество шагов должно быть положительным.");

    if (!std::isfinite(initialValue))
        throw std::invalid_argument("Начальное значение должно быть числом.");

    SimulationResult result;
    result.input.resize(static_cast<std::size_t>(steps));
    result.output.assign(static_cast<std::size_t>(steps) + 1, 0.0);
    result.output[0] = initialValue;

    for (int i = 0; i < steps; ++i) {
        result.input[static_cast<std::size_t>(i)] = signal.value(i);
    }

    for (int i = 0; i < steps; ++i) {
        const double next = model.calculateNext(
            i, result.output, result.input
        );

        if (!std::isfinite(next)) {
            throw SimulationCalculationError(
                "Получено некорректное значение на шаге "
                + std::to_string(i + 1)
            );
        }

        result.output[static_cast<std::size_t>(i + 1)] = next;
    }

    return result;
}

void Simulator::printTable(const SimulationResult& result) const {
    std::cout << "\nРезультаты моделирования\n";
    std::cout << std::left
        << std::setw(10) << "τ"
        << std::setw(18) << "u(τ)"
        << "y(τ)\n";

    std::cout << std::string(43, '-') << '\n'
        << std::fixed << std::setprecision(6);

    for (std::size_t i = 0; i < result.output.size(); ++i) {
        std::cout << std::left << std::setw(10) << i;

        if (i < result.input.size())
            std::cout << std::setw(18) << result.input[i];
        else
            std::cout << std::setw(18) << "-";

        std::cout << result.output[i] << '\n';
    }
}

void Simulator::saveCsv(
    const std::filesystem::path& path,
    const DynamicModel& model,
    const InputSignal& signal,
    const SimulationResult& result
) const {
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path());

    std::ofstream file(path);

    if (!file)
        throw CsvFileError("Не удалось создать CSV-файл.");

    file.imbue(std::locale::classic());
    file << "tau,u,y,model_code,model_name,signal_name\n";

    for (std::size_t i = 0; i < result.output.size(); ++i) {
        file << i << ',';

        if (i < result.input.size())
            file << std::setprecision(12) << result.input[i];

        file << ','
            << std::setprecision(12) << result.output[i]
            << ",\"" << model.number()
            << "\",\"" << model.name()
            << "\",\"" << signal.title() << "\"\n";
    }

    if (!file)
        throw CsvFileError("Ошибка при записи CSV-файла.");
}
