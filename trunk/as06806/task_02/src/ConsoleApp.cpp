#include "ConsoleApp.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string_view>

#include "LinearModel11.h"
#include "LinearModel19.h"
#include "NonlinearModel21.h"
#include "NonlinearModel22.h"
#include "NonlinearModel23.h"
#include "ODEModel33.h"
#include "Simulator.h"
#include "StabilityAnalyzer.h"

namespace {

std::string sanitizeForConsole(std::string_view text) {
    std::string clean;
    clean.reserve(text.size());
    for (const unsigned char ch : text) {
        if (ch >= 0x20U && ch != 0x7FU) {
            clean.push_back(static_cast<char>(ch));
        }
    }
    return clean;
}

const char* resolveModelDisplayName(std::string_view rawName) {
    if (rawName == "Модель 1.9") {
        return "Модель 1.9";
    }
    if (rawName == "Модель 2.1") {
        return "Модель 2.1";
    }
    if (rawName == "Модель 3.3") {
        return "Модель 3.3";
    }
    if (rawName == "Модель 1.1") {
        return "Модель 1.1";
    }
    if (rawName == "Модель 2.2") {
        return "Модель 2.2";
    }
    if (rawName == "Модель 2.3") {
        return "Модель 2.3";
    }
    return "Модель объекта управления";
}

const char* resolveModelCsvName(std::string_view rawCsvName) {
    if (rawCsvName == "Model 1.9") {
        return "Model 1.9";
    }
    if (rawCsvName == "Model 2.1") {
        return "Model 2.1";
    }
    if (rawCsvName == "Model 3.3") {
        return "Model 3.3";
    }
    if (rawCsvName == "Model 1.1") {
        return "Model 1.1";
    }
    if (rawCsvName == "Model 2.2") {
        return "Model 2.2";
    }
    if (rawCsvName == "Model 2.3") {
        return "Model 2.3";
    }
    return "CustomModel";
}

const char* describeStabilityStatus(StabilityStatus status) {
    switch (status) {
    case StabilityStatus::Stable:
        return "Система устойчива (все корни характеристического уравнения лежат внутри |z| < 1).";
    case StabilityStatus::Marginal:
        return "Система на границе устойчивости (|z|max = 1).";
    case StabilityStatus::Unstable:
        return "Система неустойчива (имеется корень с |z| > 1).";
    case StabilityStatus::NotApplicable:
    default:
        return "Нелинейная модель: анализ полюсов на Z-плоскости неприменим.";
    }
}

}  // namespace

ConsoleApp::ConsoleApp(std::istream& in, std::ostream& out)
    : in_(in),
      out_(out) {
}

bool ConsoleApp::readDouble(const std::string& prompt, double& value) {
    out_ << prompt;
    if (!(in_ >> value) || !std::isfinite(value)) {
        out_ << "Ошибка: необходимо ввести конечное число.\n";
        return false;
    }
    return true;
}

bool ConsoleApp::readInt(const std::string& prompt, int& value) {
    out_ << prompt;
    if (!(in_ >> value)) {
        out_ << "Ошибка: необходимо ввести целое число.\n";
        return false;
    }
    return true;
}

std::unique_ptr<Model> ConsoleApp::configureModel19() {
    double a1 = 0.0;
    double a2 = 0.0;
    double a3 = 0.0;
    double b1 = 0.0;
    out_ << "\nНастройка модели 1.9\n";
    if (!readDouble("Введите коэффициент a1: ", a1) ||
        !readDouble("Введите коэффициент a2: ", a2) ||
        !readDouble("Введите коэффициент a3: ", a3) ||
        !readDouble("Введите коэффициент b1: ", b1)) {
        return nullptr;
    }
    return std::make_unique<LinearModel19>(a1, a2, a3, b1);
}

std::unique_ptr<Model> ConsoleApp::configureModel21() {
    double a = 0.0;
    double b = 0.0;
    double c = 0.0;
    double d = 0.0;
    out_ << "\nНастройка модели 2.1\n";
    if (!readDouble("Введите коэффициент a: ", a) ||
        !readDouble("Введите коэффициент b: ", b) ||
        !readDouble("Введите коэффициент c: ", c) ||
        !readDouble("Введите коэффициент d: ", d)) {
        return nullptr;
    }
    return std::make_unique<NonlinearModel21>(a, b, c, d);
}

std::unique_ptr<Model> ConsoleApp::configureModel33() {
    double a = 0.0;
    double b = 0.0;
    double dt = 0.0;
    out_ << "\nНастройка модели 3.3\n";
    if (!readDouble("Введите коэффициент a: ", a) ||
        !readDouble("Введите коэффициент b: ", b) ||
        !readDouble("Введите шаг времени deltaT: ", dt)) {
        return nullptr;
    }
    if (dt <= 0.0) {
        out_ << "Ошибка: шаг времени должен быть больше нуля.\n";
        return nullptr;
    }
    return std::make_unique<ODEModel33>(a, b, dt);
}

std::unique_ptr<Model> ConsoleApp::configureModel11() {
    double a = 0.0;
    double b = 0.0;
    out_ << "\nНастройка модели 1.1\n";
    if (!readDouble("Введите коэффициент a: ", a) ||
        !readDouble("Введите коэффициент b: ", b)) {
        return nullptr;
    }
    return std::make_unique<LinearModel11>(a, b);
}

std::unique_ptr<Model> ConsoleApp::configureModel22() {
    double a = 0.0;
    double b = 0.0;
    double uMin = 0.0;
    double uMax = 0.0;
    out_ << "\nНастройка модели 2.2 (насыщение)\n";
    if (!readDouble("Введите коэффициент a: ", a) ||
        !readDouble("Введите коэффициент b: ", b) ||
        !readDouble("Введите порог Umin: ", uMin) ||
        !readDouble("Введите порог Umax: ", uMax)) {
        return nullptr;
    }
    if (uMin > uMax) {
        out_ << "Ошибка: Umin не может превышать Umax.\n";
        return nullptr;
    }
    return std::make_unique<NonlinearModel22>(a, b, uMin, uMax);
}

std::unique_ptr<Model> ConsoleApp::configureModel23() {
    double a = 0.0;
    double b = 0.0;
    double delta = 0.0;
    out_ << "\nНастройка модели 2.3 (зона нечувствительности)\n";
    if (!readDouble("Введите коэффициент a: ", a) ||
        !readDouble("Введите коэффициент b: ", b) ||
        !readDouble("Введите порог delta: ", delta)) {
        return nullptr;
    }
    if (delta < 0.0) {
        out_ << "Ошибка: delta не может быть отрицательной.\n";
        return nullptr;
    }
    return std::make_unique<NonlinearModel23>(a, b, delta);
}

std::unique_ptr<Model> ConsoleApp::selectAndConfigureModel() {
    out_ << "\nВыберите модель:\n"
         << "1 - Модель 1.9 (линейная, вариант 9)\n"
         << "2 - Модель 2.1 (нелинейная, вариант 9)\n"
         << "3 - Модель 3.3 (ОДУ / метод Эйлера, вариант 9)\n"
         << "4 - Модель 1.1 (линейная 1-го порядка)\n"
         << "5 - Модель 2.2 (насыщение)\n"
         << "6 - Модель 2.3 (зона нечувствительности)\n";

    int choice = 0;
    if (!readInt("Ваш выбор: ", choice) || choice < 1 || choice > 6) {
        out_ << "Ошибка: выберите модель от 1 до 6.\n";
        return nullptr;
    }

    switch (choice) {
    case 1:
        return configureModel19();
    case 2:
        return configureModel21();
    case 3:
        return configureModel33();
    case 4:
        return configureModel11();
    case 5:
        return configureModel22();
    case 6:
        return configureModel23();
    default:
        return nullptr;
    }
}

bool ConsoleApp::selectSignal(SignalType& type, double& amplitude) {
    out_ << "\nВыберите входное воздействие:\n"
         << "1 - Ступенчатое\n"
         << "2 - Импульсное\n"
         << "3 - Гармоническое\n";

    int choice = 0;
    if (!readInt("Ваш выбор: ", choice) || choice < 1 || choice > 3) {
        out_ << "Ошибка: выберите вариант от 1 до 3.\n";
        return false;
    }

    type = static_cast<SignalType>(choice);
    return readDouble("Введите амплитуду сигнала (например, 1): ", amplitude);
}

bool ConsoleApp::confirmUnstableRun() {
    out_ << "Продолжить моделирование? (y/n): ";
    std::string answer;
    if (!(in_ >> answer)) {
        return false;
    }
    return answer == "y" || answer == "Y" || answer == "yes" || answer == "1";
}

int ConsoleApp::run(const std::string& csvPath) {
    int n = 0;
    if (!readInt("Введите количество шагов моделирования: ", n) || n <= 0) {
        out_ << "Ошибка: количество шагов должно быть положительным числом.\n";
        return 1;
    }

    auto model = selectAndConfigureModel();
    if (!model) {
        return 1;
    }

    if (const StabilityReport stability = StabilityAnalyzer::analyze(*model); stability.requiresWarning()) {
        out_ << "\n" << StabilityAnalyzer::formatWarning(stability, resolveModelDisplayName(model->name())) << "\n";
        if (!confirmUnstableRun()) {
            out_ << "Моделирование отменено пользователем.\n";
            return 0;
        }
    } else if (model->isLinear()) {
        out_ << "\nАнализ устойчивости: " << describeStabilityStatus(stability.status) << "\n";
    }

    SignalType signalType = SignalType::Step;
    double amplitude = 1.0;
    if (!selectSignal(signalType, amplitude)) {
        return 1;
    }

    SignalGenerator source(signalType, amplitude);
    std::vector<SimulationPoint> points;
    try {
        points = Simulator::run(*model, source, n);
    } catch (const SimulationDivergenceError& ex) {
        out_ << "Ошибка: " << sanitizeForConsole(ex.what()) << " Измените коэффициенты модели.\n";
        return 1;
    } catch (const std::invalid_argument& ex) {
        out_ << "Ошибка: " << sanitizeForConsole(ex.what()) << "\n";
        return 1;
    }

    out_ << "\nМодель: " << resolveModelDisplayName(model->name()) << "\n\n"
         << std::setw(13) << "Шаг"
         << std::setw(15) << "u(tau)"
         << std::setw(15) << "y(tau+1)" << '\n'
         << std::string(43, '-') << '\n'
         << std::fixed << std::setprecision(4);

    for (const auto& point : points) {
        out_ << std::setw(10) << point.step
             << std::setw(15) << point.u
             << std::setw(15) << point.y << '\n';
    }

    if (!csvPath.empty()) {
        std::ofstream csv(csvPath, std::ios::out | std::ios::trunc);
        if (!csv.is_open()) {
            out_ << "Ошибка: не удалось создать файл " << sanitizeForConsole(csvPath) << ".\n";
            return 1;
        }
        Simulator::writeCsv(csv, points, resolveModelCsvName(model->csvName()), source.csvName());
        csv.close();
        if (!csv) {
            out_ << "Ошибка при записи результатов в " << sanitizeForConsole(csvPath) << ".\n";
            return 1;
        }
        out_ << "\nРезультаты сохранены в " << sanitizeForConsole(csvPath) << "\n";
    }

    return 0;
}