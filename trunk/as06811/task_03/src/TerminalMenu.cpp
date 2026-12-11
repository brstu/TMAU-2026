/**
 * @file TerminalMenu.cpp
 * @brief Реализация консольного меню и пакетного расчёта.
 */

#include "TerminalMenu.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>

#include "ControlLoopEngine.hpp"
#include "DiscretePid.hpp"
#include "IPlant.hpp"
#include "Variant10Plants.hpp"

namespace tmau::as06811 {

namespace {

template <typename Numeric>
Numeric readNumberWithDefault(std::istream& in, std::ostream& out, std::string_view label, Numeric fallback) {
    out << label << " [Enter = " << fallback << "]: ";
    std::string line;
    if (!std::getline(in, line)) {
        return fallback;
    }
    if (line.empty()) {
        return fallback;
    }
    if constexpr (std::is_same_v<Numeric, int>) {
        return std::stoi(line);
    } else {
        return std::stod(line);
    }
}

int readChoiceInRange(std::istream& in, std::ostream& out, std::string_view prompt, int low, int high) {
    out << prompt;
    std::string line;
    if (!std::getline(in, line)) {
        throw std::invalid_argument("Прерван ввод пункта меню.");
    }
    const int choice = std::stoi(line);
    if (choice < low || choice > high) {
        throw std::invalid_argument("Выбранный номер пункта выходит за допустимый диапазон.");
    }
    return choice;
}

std::unique_ptr<IPlant> buildSelectedPlant(
    std::istream& in,
    std::ostream& out,
    int modelChoice,
    bool useRecommendedParams,
    double& suggestedDt
) {
    if (modelChoice == 1) {
        suggestedDt = 0.1;
        if (useRecommendedParams) {
            return std::make_unique<QuadraticEulerPlant34>(0.002, 0.2, 0.1);
        }
        const double a = readNumberWithDefault(in, out, "Коэффициент a", 0.002);
        const double b = readNumberWithDefault(in, out, "Коэффициент b", 0.2);
        const double dt = readNumberWithDefault(in, out, "Шаг интегрирования dt", 0.1);
        suggestedDt = dt;
        return std::make_unique<QuadraticEulerPlant34>(a, b, dt);
    }

    suggestedDt = 1.0;
    if (modelChoice == 2) {
        if (useRecommendedParams) {
            return std::make_unique<DiscretePlant110>(0.6, 1.0, 0.5);
        }
        const double a1 = readNumberWithDefault(in, out, "Коэффициент a1", 0.6);
        const double b1 = readNumberWithDefault(in, out, "Коэффициент b1", 1.0);
        const double b2 = readNumberWithDefault(in, out, "Коэффициент b2", 0.5);
        return std::make_unique<DiscretePlant110>(a1, b1, b2);
    }

    if (useRecommendedParams) {
        return std::make_unique<ClampPlant22>(0.5, 2.0, -30.0, 30.0);
    }
    const double a = readNumberWithDefault(in, out, "Коэффициент a", 0.5);
    const double b = readNumberWithDefault(in, out, "Коэффициент b", 2.0);
    const double pMin = readNumberWithDefault(in, out, "Нижнее ограничение модели u_min", -30.0);
    const double pMax = readNumberWithDefault(in, out, "Верхнее ограничение модели u_max", 30.0);
    return std::make_unique<ClampPlant22>(a, b, pMin, pMax);
}

RegulatorConfig loadDefaultGainsForPlant(int modelChoice, double dt) {
    RegulatorConfig cfg;
    cfg.dt = dt;
    cfg.uMin = -250.0;
    cfg.uMax = 250.0;
    cfg.enableAntiWindup = true;

    if (modelChoice == 1) {
        cfg.kp = 13.0;
        cfg.ki = 12.0;
        cfg.kd = 0.9;
    } else if (modelChoice == 2) {
        cfg.kp = 0.24;
        cfg.ki = 0.14;
        cfg.kd = 0.04;
    } else {
        cfg.kp = 0.25;
        cfg.ki = 0.22;
        cfg.kd = 0.02;
    }
    return cfg;
}

void writeOptionalCsv(std::ostream& out, const CliOptions& opts, const LoopTrace& trace, std::string_view slug) {
    if (opts.exportCsvPath.empty()) {
        return;
    }
    std::ofstream file(opts.exportCsvPath);
    if (!file.is_open()) {
        throw std::invalid_argument("Не удалось открыть файл для записи CSV.");
    }
    ControlLoopEngine::exportCsvFile(file, trace, slug);
    out << "Траектория сохранена в CSV: " << opts.exportCsvPath << '\n';
}

void printSummaryBlock(std::ostream& out, const IPlant& plant, const DiscretePid& pid, const LoopTrace& trace) {
    out << "\n--- Сводка качества регулирования (" << plant.title() << ") ---\n"
        << "Уравнение объекта: " << plant.describeFormula() << '\n'
        << std::fixed << std::setprecision(4)
        << "Рекуррентные коэффициенты: q0=" << pid.coeffQ0()
        << ", q1=" << pid.coeffQ1()
        << ", q2=" << pid.coeffQ2() << '\n'
        << "Выполнено тактов: " << trace.samples.size() << '\n'
        << "Стабилизация достигнута: " << (trace.summary.settled ? "да" : "нет") << '\n'
        << "Остаточная ошибка e: " << trace.summary.residualError << '\n'
        << "Перерегулирование sigma: " << trace.summary.overshootPct << " %\n"
        << "Интеграл |e| (IAE): " << trace.summary.integralAbsError << '\n'
        << "Пик управления |u|_max: " << trace.summary.peakControl << '\n'
        << "Тактов в насыщении: " << trace.summary.clampCount << '\n';
}

int executeHeadlessDemo(std::ostream& out, const CliOptions& opts) {
    QuadraticEulerPlant34 plant(0.002, 0.2, 0.1);
    RegulatorConfig cfg = loadDefaultGainsForPlant(1, plant.timeStep());
    DiscretePid pid(cfg);

    LoopSettings settings;
    settings.criterion = StopCriterion::ByCount;
    settings.totalSteps = 45;
    settings.targetLevel = 50.0;

    const LoopTrace trace = ControlLoopEngine::execute(plant, pid, settings);
    out << "=== ПР №3 (Вариант 10, as06811) — Пакетный расчёт ===\n";
    ControlLoopEngine::renderConsoleReport(out, trace);
    printSummaryBlock(out, plant, pid, trace);
    writeOptionalCsv(out, opts, trace, plant.slug());
    return 0;
}

int executeInteractiveSession(std::istream& in, std::ostream& out, const CliOptions& opts) {
    out << "============================================================\n"
        << "Системы с ПИД-регулятором\n"
        << "============================================================\n"
        << "Выберите объект управления:\n"
        << "  1 - Модель 3.4  (квадратичная тепловая, Эйлер)\n"
        << "  2 - Модель 1.10 (линейная дискретная с запаздыванием u(t-2))\n"
        << "  3 - Модель 2.2  (нелинейная с насыщением входа)\n";

    const int modelChoice = readChoiceInRange(in, out, "Номер модели (1-3): ", 1, 3);
    const int paramMode = readChoiceInRange(in, out, "Параметры объекта (1 - по умолчанию, 2 - ввод вручную): ", 1, 2);

    double dt = 0.1;
    std::unique_ptr<IPlant> plant = buildSelectedPlant(in, out, modelChoice, paramMode == 1, dt);

    RegulatorConfig pidCfg = loadDefaultGainsForPlant(modelChoice, dt);
    if (const int pidMode = readChoiceInRange(in, out, "Настройка ПИД (1 - оптимальные, 2 - задать Kp/Ki/Kd, 3 - через K, T, Td): ", 1, 3);
        pidMode == 2) {
        pidCfg.kp = readNumberWithDefault(in, out, "Kp", pidCfg.kp);
        pidCfg.ki = readNumberWithDefault(in, out, "Ki", pidCfg.ki);
        pidCfg.kd = readNumberWithDefault(in, out, "Kd", pidCfg.kd);
    } else if (pidMode == 3) {
        const double k = readNumberWithDefault(in, out, "Общее усиление K", pidCfg.kp);
        const double ti = readNumberWithDefault(in, out, "Постоянная времени интегрирования T (0 = выкл)", 1.0);
        const double td = readNumberWithDefault(in, out, "Постоянная дифференцирования Td", 0.05);
        pidCfg = DiscretePid::fromTimeParams(k, ti, td, dt).settings();
    }

    pidCfg.uMin = readNumberWithDefault(in, out, "Минимум регулятора u_min", -250.0);
    pidCfg.uMax = readNumberWithDefault(in, out, "Максимум регулятора u_max", 250.0);

    DiscretePid pid(pidCfg);

    const int stopChoice = readChoiceInRange(in, out, "Режим останова (1 - Режим А: N тактов, 2 - Режим Б: |e| <= eps): ", 1, 2);
    LoopSettings loopCfg;
    loopCfg.targetLevel = readNumberWithDefault(in, out, "Уставка w", 50.0);
    if (stopChoice == 1) {
        loopCfg.criterion = StopCriterion::ByCount;
        loopCfg.totalSteps = readNumberWithDefault(in, out, "Количество шагов N", 45);
    } else {
        loopCfg.criterion = StopCriterion::ByAccuracy;
        loopCfg.epsilon = readNumberWithDefault(in, out, "Допуск точности epsilon", 0.05);
        loopCfg.holdWindow = readNumberWithDefault(in, out, "Подряд тактов внутри допуска", 3);
        loopCfg.safetyLimit = readNumberWithDefault(in, out, "Максимальный лимит шагов", 400);
    }

    const LoopTrace trace = ControlLoopEngine::execute(*plant, pid, loopCfg);
    ControlLoopEngine::renderConsoleReport(out, trace);
    printSummaryBlock(out, *plant, pid, trace);
    writeOptionalCsv(out, opts, trace, plant->slug());
    return 0;
}

} // namespace

CliOptions TerminalMenu::parseArgs(const std::vector<std::string>& args) {
    CliOptions opts;
    std::size_t idx = 0;
    while (idx < args.size()) {
        const std::string& token = args[idx];
        if (token == "--batch") {
            opts.headlessBatch = true;
            idx += 1U;
        } else if (token == "--export-csv") {
            if (idx + 1U >= args.size()) {
                throw std::invalid_argument("После флага --export-csv необходимо указать путь к файлу.");
            }
            opts.exportCsvPath = args[idx + 1U];
            idx += 2U;
        } else {
            throw std::invalid_argument("Неизвестный параметр запуска: " + token);
        }
    }
    return opts;
}

int TerminalMenu::runSession(
    std::istream& in,
    std::ostream& out,
    std::ostream& err,
    const CliOptions& opts
) {
    try {
        if (opts.headlessBatch) {
            return executeHeadlessDemo(out, opts);
        }
        return executeInteractiveSession(in, out, opts);
    } catch (const LoopDivergenceError& ex) {
        err << "[ОШИБКА УСТОЙЧИВОСТИ] " << ex.what() << '\n';
        return 1;
    } catch (const std::invalid_argument& ex) {
        err << "[ОШИБКА ПАРАМЕТРОВ] " << ex.what() << '\n';
        return 1;
    } catch (const std::out_of_range&) {
        err << "[ОШИБКА ВВОДА] Введённое число выходит за пределы представимого диапазона.\n";
        return 1;
    }
}

} // namespace tmau::as06811