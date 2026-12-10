#include "InputSignals.h"
#include "ObjectModel.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr double kDt = 0.1;

class InputError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class CsvOutputError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

int readChoice(
    std::string_view prompt,
    int minValue,
    int maxValue
) {
    std::cout << prompt;

    int choice = 0;

    if (!(std::cin >> choice) ||
        choice < minValue ||
        choice > maxValue) {
        throw InputError("Неверный выбор.");
    }

    return choice;
}

double readCoefficient(std::string_view name) {
    std::cout << "Введите коэффициент " << name << ": ";

    double value = 0.0;

    if (!(std::cin >> value) || !std::isfinite(value)) {
        throw InputError(
            "Коэффициент должен быть конечным числом."
        );
    }

    return value;
}

struct ModelSelection {
    std::unique_ptr<Model> model;
    bool hasLinearCoefficients = false;

    double a1 = 0.0;
    double a2 = 0.0;
    double a3 = 0.0;
};

ModelSelection createSelectedModel(int choice) {
    switch (choice) {
    case 1: {
        std::cout << "\nПараметры Model 1.6\n";

        const double a1 = readCoefficient("a1");
        const double a2 = readCoefficient("a2");
        const double a3 = readCoefficient("a3");
        const double b = readCoefficient("b");

        return {
            std::make_unique<Model16>(a1, a2, a3, b),
            true,
            a1,
            a2,
            a3
        };
    }

    case 2: {
        std::cout << "\nПараметры Model 2.8\n";

        const double a = readCoefficient("a");
        const double b = readCoefficient("b");
        const double c = readCoefficient("c");

        return {
            std::make_unique<Model28>(a, b, c),
            false,
            0.0, 0.0, 0.0
        };
    }

    case 3: {
        std::cout << "\nПараметры Model 3.10\n";

        const double a = readCoefficient("a");
        const double b = readCoefficient("b");

        return {
            std::make_unique<Model310>(a, b),
            false,
            0.0, 0.0, 0.0
        };
    }

    default:
        throw InputError("Неизвестная модель.");
    }
}

InputSignal readSignal() {
    const int choice = readChoice(
        "\nВыберите входное воздействие:\n"
        "1. Ступенчатое (u(tau) = 1)\n"
        "2. Импульсное (u(0) = 1, далее 0)\n"
        "3. Гармоническое (u(tau) = sin(tau))\n"
        "Ваш выбор: ",
        1,
        3
    );

    switch (choice) {
    case 1: return InputSignal::Step;
    case 2: return InputSignal::Impulse;
    case 3: return InputSignal::Harmonic;
    default: throw InputError("Неизвестный сигнал.");
    }
}

void printStability(const StabilityResult& result) {
    std::cout << "\nАнализ устойчивости Model 1.6\n"
              << "Корни характеристического уравнения:\n";

    for (std::size_t i = 0; i < result.roots.size(); ++i) {
        std::cout
            << "z" << (i + 1) << " = " << result.roots[i]
            << ", |z" << (i + 1) << "| = "
            << std::abs(result.roots[i]) << '\n';
    }

    if (!result.requiresWarning()) {
        std::cout
            << "Система асимптотически устойчива.\n";
        return;
    }

    switch (result.status) {
    case StabilityStatus::Stable:
        break;

    case StabilityStatus::Marginal:
        std::cout
            << "ПРЕДУПРЕЖДЕНИЕ: обнаружен граничный корень "
            << "(|z| приблизительно равно 1).\n"
            << "Асимптотическая устойчивость не подтверждена.\n";
        break;

    case StabilityStatus::Unstable:
        std::cout
            << "ПРЕДУПРЕЖДЕНИЕ: система неустойчива!\n"
            << "Хотя бы один корень находится вне "
            << "единичной окружности.\n"
            << "Процесс может расходиться.\n";
        break;
    }
}

void printResults(
    const std::vector<SimulationPoint>& points,
    std::string_view modelName,
    InputSignal signal
) {
    std::cout
        << "\nМодель: " << modelName
        << "\nВходное воздействие: " << signalName(signal)
        << "\n\n";

    std::cout << std::left
              << std::setw(8) << "Шаг"
              << std::setw(8) << "tau"
              << std::setw(12) << "Время"
              << std::setw(12) << "u(tau)"
              << std::setw(14) << "y(tau+1)"
              << '\n';

    std::cout << std::string(54, '-') << '\n';

    for (const auto& point : points) {
        std::cout << std::fixed << std::setprecision(4)
                  << std::left
                  << std::setw(8) << point.step
                  << std::setw(8) << point.tau
                  << std::setw(12) << point.time
                  << std::setw(12) << point.input
                  << std::setw(14) << point.output
                  << '\n';
    }
}

void writeCsv(
    const std::vector<SimulationPoint>& points,
    std::string_view signal,
    std::string_view modelName
) {
    std::ofstream out("results.csv");

    if (!out) {
        throw CsvOutputError(
            "Не удалось создать файл results.csv."
        );
    }

    out.imbue(std::locale::classic());

    out << "signal,step,tau,time,u,model,y\n";
    out << std::fixed << std::setprecision(8);

    for (const auto& point : points) {
        out << signal << ','
            << point.step << ','
            << point.tau << ','
            << point.time << ','
            << point.input << ','
            << modelName << ','
            << point.output << '\n';
    }

    if (!out) {
        throw CsvOutputError(
            "Ошибка при записи CSV-файла."
        );
    }
}

} // namespace

int main() {
    try {
        std::cin.imbue(std::locale::classic());
        std::cout.imbue(std::locale::classic());

        const int steps = readChoice(
            "Введите количество шагов n (1-100000): ",
            1,
            100000
        );

        const int modelChoice = readChoice(
            "\nВыберите модель:\n"
            "1. Model 1.6 - линейная система третьего порядка\n"
            "2. Model 2.8 - нелинейная логистическая модель\n"
            "3. Model 3.10 - дифференциальное уравнение\n"
            "Ваш выбор: ",
            1,
            3
        );

        const InputSignal signal = readSignal();

        ModelSelection selection =
            createSelectedModel(modelChoice);

        // Анализ устойчивости выполняется только для Model 1.6.
        if (selection.hasLinearCoefficients) {
            const StabilityResult stability =
                StabilityAnalyzer::analyze(
                    selection.a1,
                    selection.a2,
                    selection.a3
                );

            printStability(stability);
        }

        std::cout << "\nВыполняется симуляция...\n";

        const auto points = simulate(
            *selection.model,
            signal,
            steps,
            kDt
        );

        printResults(
            points,
            selection.model->name(),
            signal
        );

        writeCsv(
            points,
            signalId(signal),
            selection.model->name()
        );

        std::cout << "\nРезультаты сохранены в results.csv\n";

        return 0;
    }
    catch (const std::exception& ex) {
        std::cerr << "\nОшибка: " << ex.what() << '\n';
        return 1;
    }
}