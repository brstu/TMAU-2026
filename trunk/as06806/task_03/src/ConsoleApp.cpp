/**
 * @file ConsoleApp.cpp
 * @brief Реализация интерактивного консольного меню САУ с ПИД-регулятором.
 */

#include "ConsoleApp.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

#include "LinearModel19.h"
#include "NonlinearModel21.h"
#include "ODEModel33.h"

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
    if (rawName == "Модель 1.9 (линейная)") {
        return "Модель 1.9 (линейная)";
    }
    if (rawName == "Модель 2.1 (нелинейная)") {
        return "Модель 2.1 (нелинейная)";
    }
    if (rawName == "Модель 3.3 (ОДУ Эйлера)") {
        return "Модель 3.3 (ОДУ Эйлера)";
    }
    return "Объект управления";
}

const char* resolveModelCsvName(std::string_view rawCsvName) {
    if (rawCsvName == "Model_1_9") {
        return "Model_1_9";
    }
    if (rawCsvName == "Model_2_1") {
        return "Model_2_1";
    }
    if (rawCsvName == "Model_3_3") {
        return "Model_3_3";
    }
    return "PlantModel";
}

} // namespace

ConsoleApp::ConsoleApp(std::istream& in, std::ostream& out)
    : in_(in),
      out_(out) {
}

bool ConsoleApp::readDouble(std::string_view prompt, double& value) {
    out_ << prompt;
    if (!(in_ >> value) || !std::isfinite(value)) {
        out_ << "Ошибка: необходимо ввести конечное число.\n";
        return false;
    }
    return true;
}

bool ConsoleApp::readInt(std::string_view prompt, int& value) {
    out_ << prompt;
    if (!(in_ >> value)) {
        out_ << "Ошибка: необходимо ввести целое число.\n";
        return false;
    }
    return true;
}

std::unique_ptr<Model> ConsoleApp::buildLinear19() {
    double a1 = 0.0;
    double a2 = 0.0;
    double a3 = 0.0;
    double b1 = 0.0;
    out_ << "\nНастройка объекта: Модель 1.9 (линейная)\n";
    if (!readDouble("Введите a1: ", a1)
        || !readDouble("Введите a2: ", a2)
        || !readDouble("Введите a3: ", a3)
        || !readDouble("Введите b1: ", b1)) {
        return nullptr;
    }
    return std::make_unique<LinearModel19>(a1, a2, a3, b1);
}

std::unique_ptr<Model> ConsoleApp::buildNonlinear21() {
    double a = 0.0;
    double b = 0.0;
    double c = 0.0;
    double d = 0.0;
    out_ << "\nНастройка объекта: Модель 2.1 (нелинейная)\n";
    if (!readDouble("Введите a: ", a)
        || !readDouble("Введите b: ", b)
        || !readDouble("Введите c: ", c)
        || !readDouble("Введите d: ", d)) {
        return nullptr;
    }
    return std::make_unique<NonlinearModel21>(a, b, c, d);
}

std::unique_ptr<Model> ConsoleApp::buildOde33(double& dtOut) {
    double a = 0.0;
    double b = 0.0;
    double dt = 0.1;
    out_ << "\nНастройка объекта: Модель 3.3 (ОДУ Эйлера)\n";
    if (!readDouble("Введите a: ", a)
        || !readDouble("Введите b: ", b)
        || !readDouble("Введите шаг времени deltaT (> 0): ", dt)) {
        return nullptr;
    }
    if (dt <= 0.0) {
        out_ << "Ошибка: шаг deltaT должен быть положительным.\n";
        return nullptr;
    }
    dtOut = dt;
    return std::make_unique<ODEModel33>(a, b, dt);
}

std::unique_ptr<Model> ConsoleApp::selectPlant(double& recommendedDt) {
    out_ << "Выберите объект управления (вариант 9, ПР №1):\n"
         << "1 - Модель 3.3 (тепловой объект, ОДУ Эйлера)\n"
         << "2 - Модель 1.9 (линейная дискретная модель)\n"
         << "3 - Модель 2.1 (нелинейная дискретная модель)\n";

    int choice = 0;
    if (!readInt("Ваш выбор (1-3): ", choice) || choice < 1 || choice > 3) {
        out_ << "Ошибка: выберите объект от 1 до 3.\n";
        return nullptr;
    }

    recommendedDt = 1.0;
    if (choice == 1) {
        return buildOde33(recommendedDt);
    }
    if (choice == 2) {
        return buildLinear19();
    }
    return buildNonlinear21();
}

bool ConsoleApp::configurePid(PidGains& gains, double defaultDt) {
    out_ << "\nНастройка ПИД-регулятора (шаг dt = " << defaultDt << "):\n";
    gains.dt = defaultDt;
    if (!readDouble("Введите Kp: ", gains.kp)
        || !readDouble("Введите Ki: ", gains.ki)
        || !readDouble("Введите Kd: ", gains.kd)
        || !readDouble("Введите минимальное управление Umin: ", gains.uMin)
        || !readDouble("Введите максимальное управление Umax: ", gains.uMax)) {
        return false;
    }
    if (gains.uMin > gains.uMax) {
        out_ << "Ошибка: Umin не может превышать Umax.\n";
        return false;
    }
    gains.antiWindup = true;
    return true;
}

bool ConsoleApp::configureSimulation(SimulationConfig& config) {
    if (!readDouble("\nВведите заданную температуру (уставка w): ", config.setpoint)) {
        return false;
    }

    out_ << "\nВыберите режим симуляции:\n"
         << "1 - Режим А: фиксированное число шагов n\n"
         << "2 - Режим Б: до достижения |e| <= epsilon\n";

    int modeChoice = 0;
    if (!readInt("Ваш выбор (1-2): ", modeChoice) || (modeChoice != 1 && modeChoice != 2)) {
        out_ << "Ошибка: выберите режим 1 или 2.\n";
        return false;
    }

    if (modeChoice == 1) {
        config.mode = SimulationMode::FixedSteps;
        if (!readInt("Введите количество шагов n: ", config.steps) || config.steps <= 0) {
            out_ << "Ошибка: количество шагов должно быть > 0.\n";
            return false;
        }
        return true;
    }

    config.mode = SimulationMode::Tolerance;
    if (!readDouble("Введите допустимую ошибку epsilon (> 0): ", config.tolerance)
        || config.tolerance <= 0.0) {
        out_ << "Ошибка: допуск epsilon должен быть > 0.\n";
        return false;
    }
    if (!readInt("Введите лимит шагов безопасности (например, 500): ", config.maxSteps)
        || config.maxSteps <= 0) {
        out_ << "Ошибка: лимит шагов должен быть > 0.\n";
        return false;
    }
    return true;
}

void ConsoleApp::printSummary(const SimulationResult& result, std::string_view modelLabel) {
    out_ << "\nОбъект управления: " << modelLabel << '\n';
    ClosedLoopSimulator::printTable(out_, result);
    out_ << std::fixed << std::setprecision(4)
         << "\nИтоги регулирования:\n"
         << "  Выполнено шагов:         " << result.points.size() << '\n'
         << "  Перерегулирование:       " << result.metrics.overshootPercent << " %\n"
         << "  Установившаяся ошибка:   " << result.metrics.steadyStateError << '\n'
         << "  IAE (сумма |e|):         " << result.metrics.iae << '\n'
         << "  Шагов в насыщении:       " << result.metrics.saturatedSteps << '\n'
         << "  Режим достигнут:         " << (result.metrics.converged ? "да" : "нет") << '\n';
}

int ConsoleApp::run(std::string_view csvPath) {
    double recommendedDt = 0.1;
    std::unique_ptr<Model> model = selectPlant(recommendedDt);
    if (!model) {
        return 1;
    }

    PidGains gains;
    if (!configurePid(gains, recommendedDt)) {
        return 1;
    }

    SimulationConfig config;
    if (!configureSimulation(config)) {
        return 1;
    }

    try {
        PidController pid(gains);
        const SimulationResult result = ClosedLoopSimulator::run(*model, pid, config);
        printSummary(result, resolveModelDisplayName(model->name()));

        if (!csvPath.empty()) {
            const std::string csvPathStr(csvPath);
            std::ofstream csv(csvPathStr, std::ios::out | std::ios::trunc);
            if (!csv.is_open()) {
                out_ << "Ошибка: не удалось открыть файл " << sanitizeForConsole(csvPath) << ".\n";
                return 1;
            }
            ClosedLoopSimulator::writeCsv(csv, result, resolveModelCsvName(model->csvName()));
            csv.close();
            out_ << "CSV-отчёт сохранён в " << sanitizeForConsole(csvPath) << '\n';
        }
    } catch (const SimulationError& ex) {
        out_ << "Ошибка симуляции: " << sanitizeForConsole(ex.what()) << '\n';
        return 1;
    } catch (const std::invalid_argument& ex) {
        out_ << "Ошибка параметров: " << sanitizeForConsole(ex.what()) << '\n';
        return 1;
    }

    return 0;
}
