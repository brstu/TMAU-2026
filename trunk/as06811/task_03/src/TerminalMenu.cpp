/**
 * @file TerminalMenu.cpp
 * @brief Реализация консольного меню и пакетного расчёта для варианта 10.
 */

#include "TerminalMenu.hpp"

#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <type_traits>

#include "ControlLoopEngine.hpp"
#include "DiscretePid.hpp"
#include "IPlant.hpp"
#include "ProcessModels.hpp"

namespace tmau::as06811 {

namespace {

std::string trimWhitespace(std::string_view raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start])) != 0) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1])) != 0) {
        --end;
    }
    return std::string(raw.substr(start, end - start));
}

std::string normalizeNumericToken(std::string text) {
    for (char& ch : text) {
        if (ch == ',') {
            ch = '.';
        }
    }
    return text;
}

template <typename Numeric>
bool tryParseNumeric(const std::string& token, Numeric& parsedOut) {
    std::size_t consumed = 0;
    try {
        if constexpr (std::is_same_v<Numeric, int>) {
            const int parsed = std::stoi(token, &consumed);
            if (consumed == token.size()) {
                parsedOut = parsed;
                return true;
            }
        } else {
            const double parsed = std::stod(token, &consumed);
            if (consumed == token.size() && std::isfinite(parsed)) {
                parsedOut = parsed;
                return true;
            }
        }
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
    return false;
}

template <typename Numeric>
Numeric readNumberWithDefault(std::istream& in, std::ostream& out, std::string_view label, Numeric fallback) {
    for (int attempt = 0; attempt < 5; ++attempt) {
        out << "Введите " << label << " [Enter = " << fallback << "]: ";
        out.flush();

        std::string rawLine;
        if (!std::getline(in, rawLine)) {
            return fallback;
        }
        const std::string trimmed = trimWhitespace(rawLine);
        if (trimmed.empty()) {
            return fallback;
        }

        if (Numeric parsed{}; tryParseNumeric(normalizeNumericToken(trimmed), parsed)) {
            return parsed;
        }
        out << "Некорректный ввод \"" << trimmed << "\". Введите число или нажмите Enter.\n";
    }
    throw std::invalid_argument("Превышено число попыток ввода числового параметра.");
}

int readChoiceInRange(std::istream& in, std::ostream& out, std::string_view prompt, int low, int high) {
    for (int attempt = 0; attempt < 5; ++attempt) {
        out << prompt;
        out.flush();

        std::string rawLine;
        if (!std::getline(in, rawLine)) {
            throw std::invalid_argument("Прерван ввод пункта меню.");
        }
        const std::string trimmed = trimWhitespace(rawLine);
        if (trimmed.empty()) {
            continue;
        }

        if (int choice = 0; tryParseNumeric(trimmed, choice) && choice >= low && choice <= high) {
            return choice;
        }
        out << "Введите целое число от " << low << " до " << high << ".\n";
    }
    throw std::invalid_argument("Выбранный номер пункта выходит за допустимый диапазон.");
}

std::unique_ptr<IPlant> buildSelectedPlant(
    std::istream& in,
    std::ostream& out,
    int modelChoice,
    double& suggestedDt
) {
    if (modelChoice == 1) {
        out << "\nНастройка объекта: Модель 3.4 (квадратичная тепловая, Эйлер)\n";
        const double a = readNumberWithDefault(in, out, "коэффициент a", 0.002);
        const double b = readNumberWithDefault(in, out, "коэффициент b", 0.2);
        const double dt = readNumberWithDefault(in, out, "шаг интегрирования dt", 0.1);
        suggestedDt = dt;
        return std::make_unique<QuadraticEulerPlant34>(a, b, dt);
    }

    suggestedDt = 1.0;
    if (modelChoice == 2) {
        out << "\nНастройка объекта: Модель 1.10 (линейная с запаздыванием u(t-2))\n";
        const double a1 = readNumberWithDefault(in, out, "коэффициент a1", 0.6);
        const double b1 = readNumberWithDefault(in, out, "коэффициент b1", 1.0);
        const double b2 = readNumberWithDefault(in, out, "коэффициент b2", 0.5);
        return std::make_unique<DiscretePlant110>(a1, b1, b2);
    }

    out << "\nНастройка объекта: Модель 2.2 (нелинейная с насыщением)\n";
    const double a = readNumberWithDefault(in, out, "коэффициент a", 0.5);
    const double b = readNumberWithDefault(in, out, "коэффициент b", 2.0);
    const double pMin = readNumberWithDefault(in, out, "нижнее ограничение модели u_min", -30.0);
    const double pMax = readNumberWithDefault(in, out, "верхнее ограничение модели u_max", 30.0);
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

void printPlantBanner(std::ostream& out, const IPlant& plant) {
    out << "\nВыбранный объект: " << plant.title() << '\n'
        << "Уравнение:        " << plant.describeFormula() << '\n';
}

void printSummaryBlock(std::ostream& out, const DiscretePid& pid, const LoopTrace& trace) {
    out << std::fixed << std::setprecision(4)
        << "\nРезультаты регулирования:\n"
        << "  Выполнено тактов:        " << trace.samples.size() << '\n'
        << "  Перерегулирование:       " << trace.summary.overshootPct << " %\n"
        << "  Остаточная ошибка:       " << trace.summary.residualError << '\n'
        << "  Сумма |e| (IAE):         " << trace.summary.integralAbsError << '\n'
        << "  Пик управления |u|:      " << trace.summary.peakControl << '\n'
        << "  Тактов в насыщении:      " << trace.summary.clampCount << '\n'
        << "  Стабилизация достигнута: " << (trace.summary.settled ? "да" : "нет") << '\n'
        << "  Параметры q0, q1, q2:    " << pid.coeffQ0()
        << ", " << pid.coeffQ1()
        << ", " << pid.coeffQ2() << '\n';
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
    printPlantBanner(out, plant);
    ControlLoopEngine::renderConsoleReport(out, trace);
    printSummaryBlock(out, pid, trace);
    writeOptionalCsv(out, opts, trace, plant.slug());
    return 0;
}

int executeInteractiveSession(std::istream& in, std::ostream& out, const CliOptions& opts) {
    out << "============================================================\n"
        << " ПР №3 | Системы с ПИД-регулятором | Вариант 10 (as06811)\n"
        << "============================================================\n"
        << "Выберите объект управления:\n"
        << "  1 - Модель 3.4  (квадратичная тепловая, Эйлер)\n"
        << "  2 - Модель 1.10 (линейная дискретная с запаздыванием u(t-2))\n"
        << "  3 - Модель 2.2  (нелинейная с насыщением входа)\n";

    const int modelChoice = readChoiceInRange(in, out, "Ваш выбор (1-3): ", 1, 3);

    double dt = 0.1;
    std::unique_ptr<IPlant> plant = buildSelectedPlant(in, out, modelChoice, dt);

    RegulatorConfig pidCfg = loadDefaultGainsForPlant(modelChoice, dt);
    out << "\nНастройка ПИД-регулятора (шаг dt = " << dt << "):\n"
        << "  1 - Ввод коэффициентов Kp, Ki, Kd\n"
        << "  2 - Ввод постоянных времени K, T, Td\n";
    if (const int pidMode = readChoiceInRange(in, out, "Способ настройки (1-2): ", 1, 2); pidMode == 1) {
        pidCfg.kp = readNumberWithDefault(in, out, "Kp", pidCfg.kp);
        pidCfg.ki = readNumberWithDefault(in, out, "Ki", pidCfg.ki);
        pidCfg.kd = readNumberWithDefault(in, out, "Kd", pidCfg.kd);
    } else {
        const double k = readNumberWithDefault(in, out, "общее усиление K", pidCfg.kp);
        const double ti = readNumberWithDefault(in, out, "постоянную интегрирования T (0 = выкл)", 1.0);
        const double td = readNumberWithDefault(in, out, "постоянную дифференцирования Td", 0.05);
        pidCfg = DiscretePid::fromTimeParams(k, ti, td, dt).settings();
    }

    pidCfg.uMin = readNumberWithDefault(in, out, "минимум регулятора u_min", -250.0);
    pidCfg.uMax = readNumberWithDefault(in, out, "максимум регулятора u_max", 250.0);

    DiscretePid pid(pidCfg);

    out << "\nПараметры моделирования:\n";
    LoopSettings loopCfg;
    loopCfg.targetLevel = readNumberWithDefault(in, out, "уставку w", 50.0);
    if (const int stopChoice = readChoiceInRange(
            in,
            out,
            "Режим останова (1 - Режим А: N тактов, 2 - Режим Б: |e| <= eps): ",
            1,
            2
        );
        stopChoice == 1) {
        loopCfg.criterion = StopCriterion::ByCount;
        loopCfg.totalSteps = readNumberWithDefault(in, out, "количество шагов N", 45);
    } else {
        loopCfg.criterion = StopCriterion::ByAccuracy;
        loopCfg.epsilon = readNumberWithDefault(in, out, "допуск точности epsilon", 0.05);
        loopCfg.holdWindow = readNumberWithDefault(in, out, "подряд тактов внутри допуска", 3);
        loopCfg.safetyLimit = readNumberWithDefault(in, out, "максимальный лимит шагов", 400);
    }

    const LoopTrace trace = ControlLoopEngine::execute(*plant, pid, loopCfg);
    printPlantBanner(out, *plant);
    ControlLoopEngine::renderConsoleReport(out, trace);
    printSummaryBlock(out, pid, trace);
    writeOptionalCsv(out, opts, trace, plant->slug());
    return 0;
}

} // namespace

CliOptions TerminalMenu::parseArgs(const std::vector<std::string>& args) {
    CliOptions opts;
    bool expectCsvPath = false;
    for (const std::string& token : args) {
        if (expectCsvPath) {
            opts.exportCsvPath = token;
            expectCsvPath = false;
            continue;
        }
        if (token == "--batch") {
            opts.headlessBatch = true;
            continue;
        }
        if (token == "--export-csv") {
            expectCsvPath = true;
            continue;
        }
        throw std::invalid_argument("Неизвестный параметр запуска: " + token);
    }
    if (expectCsvPath) {
        throw std::invalid_argument("После флага --export-csv необходимо указать путь к файлу.");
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
