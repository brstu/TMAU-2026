#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "csv_writer.h"
#include "input_signal.h"
#include "model.h"
#include "simulator.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace {

template <typename Value>
Value requestValue(const std::string& prompt) {
    Value entered{};
    for (;;) {
        std::cout << prompt;
        if (std::cin >> entered) {
            return entered;
        }
        std::cout << "Некорректный ввод. Попробуйте еще раз.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

int requestOption(const std::string& prompt, int first, int last) {
    int option{};
    do {
        option = requestValue<int>(prompt);
        if (option < first || option > last) {
            std::cout << "Введите число от " << first << " до " << last << ".\n";
        }
    } while (option < first || option > last);
    return option;
}

std::unique_ptr<InputSignal> buildSignal(int selected) {
    if (selected == 1) return std::make_unique<StepSignal>();
    if (selected == 2) return std::make_unique<ImpulseSignal>();
    return std::make_unique<HarmonicSignal>();
}

std::unique_ptr<Model> buildModel(int selected, double& integrationStep) {
    if (selected == 1) {
        const double a = requestValue<double>("Коэффициент a (например, 0.8): ");
        const double b = requestValue<double>("Коэффициент b (например, 0.2): ");
        int delay = requestValue<int>("Задержка k, целое число >= 1 (например, 1): ");
        while (delay < 1) {
            std::cout << "Задержка должна быть не меньше 1.\n";
            delay = requestValue<int>("Задержка k (например, 1): ");
        }
        return std::make_unique<LinearModel12>(a, b, static_cast<std::size_t>(delay));
    }

    if (selected == 2) {
        const double a1 = requestValue<double>("Коэффициент a1 (например, 0.1): ");
        const double a2 = requestValue<double>("Коэффициент a2 (например, 0.2): ");
        const double b = requestValue<double>("Коэффициент b (например, 0.1): ");
        return std::make_unique<NonlinearModel26>(a1, a2, b);
    }

    const double a = requestValue<double>("Коэффициент a (например, 0.5): ");
    const double b = requestValue<double>("Коэффициент b (например, 0.2): ");
    do {
        integrationStep = requestValue<double>("Шаг интегрирования dt > 0 (например, 0.1): ");
        if (integrationStep <= 0.0) {
            std::cout << "Шаг интегрирования должен быть положительным.\n";
        }
    } while (integrationStep <= 0.0);
    return std::make_unique<DifferentialModel310>(a, b);
}

std::filesystem::path locatePlotFile(const char* programName) {
    std::vector<std::filesystem::path> origins;
    std::error_code error;
    const auto workingDirectory = std::filesystem::current_path(error);
    if (!error) origins.push_back(workingDirectory);

    if (programName && *programName) {
        error.clear();
        const auto executable = std::filesystem::absolute(programName, error);
        if (!error) origins.push_back(executable.parent_path());
    }

    for (auto folder : origins) {
        while (!folder.empty()) {
            const auto possibleScript = folder / "plot.py";
            error.clear();
            if (std::filesystem::is_regular_file(possibleScript, error)) {
                return possibleScript;
            }
            const auto parent = folder.parent_path();
            if (parent.empty() || parent == folder) break;
            folder = parent;
        }
    }
    return {};
}

void displayPlot(const std::filesystem::path& script) {
    std::cout << "\nЗапуск построения графика...\n";
#ifdef _WIN32
    const std::wstring command = L"py \"" + script.wstring() + L"\"";
    const int exitCode = _wsystem(command.c_str());
#else
    const std::string command = "python3 \"" + script.string() + "\"";
    const int exitCode = std::system(command.c_str());
#endif
    if (exitCode != 0) {
        std::cout << "Не удалось построить график. Проверьте Python и Matplotlib.\n";
    }
}

}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    std::cout << "==============================================\n"
              << "Лабораторная работа: моделирование объекта\n"
              << "Вариант 12: модели 1.2, 2.6 и 3.10\n"
              << "==============================================\n\n"
              << "Выберите модель:\n"
              << "1. Model 1.2 — линейная модель с задержкой управления\n"
              << "2. Model 2.6 — нелинейная полиномиальная модель\n"
              << "3. Model 3.10 — дифференциальное уравнение\n";

    const int modelChoice = requestOption("Номер модели (например, 1): ", 1, 3);
    std::cout << "\nВыберите входное воздействие:\n"
              << "1. Ступенчатое: u(tau) = 1\n"
              << "2. Импульсное: u(0) = 1, далее 0\n"
              << "3. Гармоническое: u(tau) = sin(tau)\n";
    const int signalChoice = requestOption("Номер сигнала (например, 2): ", 1, 3);

    const int requestedSteps = requestValue<int>("Количество шагов n (например, 50): ");
    if (requestedSteps < 1 || requestedSteps > 100000) {
        std::cout << "Количество шагов должно быть от 1 до 100000.\n";
        return 1;
    }
    const auto steps = static_cast<std::size_t>(requestedSteps);
    const double initialState = requestValue<double>("Начальное значение y(0) (например, 0): ");

    double integrationStep = 1.0;
    const auto model = buildModel(modelChoice, integrationStep);
    const auto signal = buildSignal(signalChoice);

    std::cout << "\nВыбрана модель: " << model->name() << '\n'
              << "Входное воздействие: " << signal->name() << '\n'
              << "Число шагов: " << steps << ", y(0) = " << initialState << '\n';
    if (modelChoice == 3) {
        std::cout << "Шаг интегрирования dt = " << integrationStep << '\n';
    }

    if (const std::string stabilityMessage = model->stabilityInfo();
        !stabilityMessage.empty()) {
        std::cout << '\n' << stabilityMessage << '\n';
    }

    const Simulator engine;
    const auto data = engine.run(*model, *signal, steps, initialState, integrationStep);
    if (data.empty()) {
        std::cout << "Нет результатов для сохранения.\n";
        return 1;
    }
    CsvWriter::printTable(data);

    const auto plotScript = locatePlotFile(argc > 0 ? argv[0] : nullptr);
    std::error_code error;
    const auto outputFolder = plotScript.empty()
        ? std::filesystem::current_path(error)
        : plotScript.parent_path();
    const auto csvFile = outputFolder / "results.csv";

    if (plotScript.empty()) {
        std::cout << "\nПредупреждение: plot.py не найден.\n"
                  << "CSV будет сохранен в рабочую папку программы.\n";
    }
    if (!CsvWriter::save(csvFile.string(), data, model->name(), signal->name())) {
        std::cout << "Не удалось сохранить CSV-файл: " << csvFile.string() << '\n';
        return 1;
    }

    std::cout << "\nТаблица сохранена в файл: " << csvFile.string() << '\n';
    if (plotScript.empty()) {
        std::cout << "Построение графика пропущено: файл plot.py не найден.\n";
    } else {
        displayPlot(plotScript);
    }
    return 0;
}
