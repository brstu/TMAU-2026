// Практическая работа №2 (вариант 1): моделирование объекта управления,
// модели 1.1 (линейная), 2.3 (нелинейная), 3.5 (дифференциальное уравнение).
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "PlotLauncher.h"
#include "Simulation.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

// Читает строку; при пустом вводе или конце ввода возвращается пустая строка.
std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

bool parseDouble(std::string text, double& value) {
    for (char& symbol : text) {
        if (symbol == ',') symbol = '.';
    }
    char* end = nullptr;
    value = std::strtod(text.c_str(), &end);
    return end != text.c_str() && *end == '\0' && std::isfinite(value);
}

bool parseInt(const std::string& text, int& value) {
    char* end = nullptr;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    value = static_cast<int>(parsed);
    return end != text.c_str() && *end == '\0' && parsed == value;
}

int askInt(const std::string& name, int defaultValue, int minValue, int maxValue) {
    for (;;) {
        const std::string line = readLine("  " + name + " [" + std::to_string(defaultValue) + "]: ");
        if (line.empty()) return defaultValue;
        if (int value = 0; parseInt(line, value) && value >= minValue && value <= maxValue) return value;
        std::cout << "  Введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

// isValid (необязательная) проверяет допустимость значения; requirement — пояснение для пользователя.
double askDouble(const std::string& name, double defaultValue,
                 const std::function<bool(double)>& isValid = nullptr, const char* requirement = "") {
    for (;;) {
        const std::string line = readLine("  " + name + " [" + std::to_string(defaultValue) + "]: ");
        if (line.empty()) return defaultValue;
        double value = 0;
        if (!parseDouble(line, value)) {
            std::cout << "  Введите корректное число.\n";
        } else if (!isValid || isValid(value)) {
            return value;
        } else {
            std::cout << "  Значение должно быть " << requirement << ".\n";
        }
    }
}

bool isNonNegative(double value) {
    return value >= 0.0;
}

bool isPositive(double value) {
    return value > 0.0;
}

std::unique_ptr<Model> chooseModel() {
    std::cout << "Выберите модель:\n"
                 "  1. Model 1.1 — линейная:      y(t+1) = a*y(t) + b*u(t)\n"
                 "  2. Model 2.3 — нелинейная:    y(t+1) = a*y(t) + b*deadzone(u(t))\n"
                 "  3. Model 3.5 — диф. уравнение: dy/dt = b*sin(u), метод Эйлера\n";
    const int choice = askInt("Номер модели", 1, 1, 3);

    std::cout << "Параметры модели (Enter — значение по умолчанию):\n";
    switch (choice) {
        case 1: {
            const double a = askDouble("a", 0.8);
            const double b = askDouble("b", 0.5);
            return std::make_unique<FirstOrderModel>(a, b);
        }
        case 2: {
            const double a = askDouble("a", 0.8);
            const double b = askDouble("b", 0.5);
            const double delta = askDouble("delta (зона нечувствительности)", 0.3, isNonNegative, "не меньше нуля");
            return std::make_unique<DeadZoneModel>(a, b, delta);
        }
        default: {
            const double b = askDouble("b", 1.0);
            const double dt = askDouble("dt (шаг интегрирования)", 0.1, isPositive, "больше нуля");
            return std::make_unique<SineDriveModel>(b, dt);
        }
    }
}

std::vector<InputKind> chooseInputs() {
    std::cout << "\nВходное воздействие:\n"
                 "  1. ступенчатое   u = A\n"
                 "  2. импульсное    u(0) = 1, u(t > 0) = 0\n"
                 "  3. гармоническое u = sin(t)\n"
                 "  4. все три\n";
    switch (askInt("Номер воздействия", 4, 1, 4)) {
        case 1: return {InputKind::Step};
        case 2: return {InputKind::Impulse};
        case 3: return {InputKind::Harmonic};
        default: return {InputKind::Step, InputKind::Impulse, InputKind::Harmonic};
    }
}

struct Experiment {
    int steps;
    double y0;
    double amplitude;
};

void runInput(const Model& model, InputKind kind, const Experiment& experiment,
              std::vector<std::string>& csvFiles) {
    std::cout << "\n  -- " << inputLabel(kind) << ", n = " << experiment.steps << "\n";
    const std::vector<Sample> samples =
        simulate(model, kind, experiment.steps, experiment.y0, experiment.amplitude);
    if (samples.size() < static_cast<std::size_t>(experiment.steps) + 1) {
        std::cout << "  ! Расходимость: y перестало быть числом, расчёт остановлен на шаге "
                  << samples.back().tau << "\n";
    }
    printTable(samples, std::cout);

    const std::string path = "output/model_" + model.id() + "_" + inputTag(kind) + ".csv";
    if (saveCsv(samples, path)) {
        std::cout << "  CSV: " << path << "\n";
        csvFiles.push_back(path);
    } else {
        std::cout << "  Не удалось сохранить " << path << "\n";
    }
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "==============================================\n"
                 "Практическая работа №2, вариант 1\n"
                 "==============================================\n\n";

    const std::unique_ptr<Model> model = chooseModel();
    const std::vector<InputKind> kinds = chooseInputs();

    std::cout << "\nПараметры эксперимента:\n";
    Experiment experiment{};
    experiment.steps = askInt("n (число шагов симуляции)", 20, 1, 100000);
    experiment.y0 = askDouble("y0 (начальное значение)", 0.0);
    experiment.amplitude = askDouble("A (амплитуда ступеньки)", 1.0);

    std::error_code error;
    std::filesystem::create_directories("output", error);
    if (error) {
        std::cerr << "Не удалось создать каталог output: " << error.message() << "\n";
        return 1;
    }

    std::cout << "\n=== Модель " << model->id() << ": " << model->title() << " ===\n";
    reportStability(*model, std::cout);

    std::vector<std::string> csvFiles;
    for (const InputKind kind : kinds) runInput(*model, kind, experiment, csvFiles);

    showPlots(argc > 0 ? argv[0] : "", csvFiles);
    return 0;
}