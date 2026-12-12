/**
 * @file main.cpp
 * @brief Консольный интерфейс практической работы №3 (вариант 4).
 *
 * Программа поддерживает два режима:
 * - интерактивный: выбор объекта, коэффициентов, настроек ПИД и режима А/Б;
 * - @c --examples: генерация CSV-файлов для отчёта и графиков.
 */

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "PID.h"
#include "Simulation.h"

namespace {

/**
 * @brief Готовый набор параметров для демонстрационных расчётов.
 */
struct Preset {
    const char* key;      ///< короткое имя для имён файлов.
    PlantType type;       ///< тип объекта.
    PlantParams params;   ///< коэффициенты объекта.
    double dt;            ///< шаг квантования.
    double uMin;          ///< нижний предел управления.
    double uMax;          ///< верхний предел управления.
    double kp;            ///< пропорциональный коэффициент.
    double ki;            ///< интегральный коэффициент.
    double kd;            ///< дифференциальный коэффициент.
    int fixedSteps;       ///< число тактов для режима А.
    double w1;            ///< первая уставка.
    double w2;            ///< вторая уставка.
};

/**
 * @brief Ошибка записи файлов с результатами расчёта.
 */
class OutputFileError : public std::runtime_error {
public:
    /**
     * @param message описание ошибки.
     */
    explicit OutputFileError(const std::string& message)
        : std::runtime_error(message) {}
};

const std::array<Preset, 3> kPresets = {{
    {"model14", PlantType::Linear14, {0.98, 0.0, 0.0, 0.1},
     1.0, -100.0, 100.0, 1.0, 10.0, 0.0, 100, 1.0, 2.0},
    {"model26", PlantType::NonLinear26, {0.0, 0.02, 0.1, 0.2},
     1.0, 0.0, 5.0, 0.5, 0.5, 0.0, 80, 1.0, 2.0},
    {"model38", PlantType::DiffEq38, {0.0, 1.0, 0.05, 1.0},
     0.1, -20.0, 20.0, 3.0, 2.0, 0.1, 200, 2.0, 5.0},
}};

/// Допуски по ошибке для режима Б.
const std::array<double, 4> kEpsList = {0.5, 0.2, 0.1, 0.05};

const Preset& presetFor(PlantType type) {
    for (const Preset& preset : kPresets) {
        if (preset.type == type) {
            return preset;
        }
    }
    throw std::invalid_argument("unknown plant type");
}

int readInt(const std::string& prompt, int minValue, int maxValue) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minValue && value <= maxValue) {
            return value;
        }
        std::cout << "Ошибка ввода. Повторите.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

double readDouble(const std::string& prompt) {
    double value = 0.0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && std::isfinite(value)) {
            return value;
        }
        std::cout << "Ошибка ввода. Повторите.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

PlantType readPlantType() {
    std::cout << "\nОбъект управления (вариант 4):\n"
              << "1 - Model 1.4 (линейная, дискретный интегратор с потерями)\n"
              << "2 - Model 2.6 (нелинейная, кубическая)\n"
              << "3 - Model 3.8 (дифференциальное уравнение, метод Эйлера)\n";
    const int choice = readInt("Ваш выбор: ", 1, 3);
    return static_cast<PlantType>(choice);
}

PlantParams readParams(PlantType type) {
    const PlantParams defaults = defaultParams(type);
    std::cout << "\nКоэффициенты объекта:\n"
              << "1 - параметры по умолчанию\n"
              << "2 - ввести вручную\n";
    if (readInt("Ваш выбор: ", 1, 2) == 1) {
        return defaults;
    }

    PlantParams params = defaults;
    if (type == PlantType::Linear14) {
        params.a = readDouble("a = ");
        params.b = readDouble("b = ");
    } else {
        params.a1 = readDouble("a1 = ");
        params.a2 = readDouble("a2 = ");
        params.b = readDouble("b = ");
    }
    return params;
}

/**
 * @brief Считает показатели качества переходного процесса.
 */
struct Metrics {
    double yEnd = 0.0;     ///< конечное значение выхода.
    double eEnd = 0.0;     ///< конечная ошибка.
    double uEnd = 0.0;     ///< конечное управление.
    double overshoot = 0.0; ///< перерегулирование, %.
    int settling = 0;      ///< время регулирования (коридор 5 %), тактов.
};

Metrics computeMetrics(const std::vector<Record>& rows, double w) {
    Metrics metrics;
    if (rows.empty()) {
        return metrics;
    }

    double maxY = rows.front().y;
    for (const Record& row : rows) {
        maxY = std::max(maxY, row.y);
    }

    const double band = 0.05 * std::fabs(w);
    metrics.yEnd = rows.back().y;
    metrics.eEnd = rows.back().e;
    metrics.uEnd = rows.back().u;
    metrics.overshoot = (w != 0.0) ? std::max(0.0, (maxY - w) / std::fabs(w) * 100.0) : 0.0;

    metrics.settling = 0;
    for (std::size_t i = rows.size(); i > 0; --i) {
        if (std::fabs(rows[i - 1].y - w) > band) {
            metrics.settling = static_cast<int>(i);
            break;
        }
    }
    return metrics;
}

std::string makeName(const std::string& prefix, double w) {
    std::ostringstream name;
    name << prefix << "_w" << static_cast<int>(w) << ".csv";
    return name.str();
}

void writeCsvOrThrow(const std::vector<Record>& rows, const std::filesystem::path& path) {
    if (!saveCsv(rows, path.string())) {
        throw OutputFileError("cannot write " + path.string());
    }
}

void writeSummaryHeader(std::ostream& out) {
    out << "case,model,w,mode,steps,steady,y_end,e_end,u_end,overshoot,settling\n";
    out << std::setprecision(10);
}

void writeSummaryRow(std::ostream& out, const std::string& caseName,
                     const std::string& model, double w, const std::string& mode,
                     const std::vector<Record>& rows, bool steady) {
    const Metrics metrics = computeMetrics(rows, w);
    out << caseName << ',' << model << ',' << w << ',' << mode << ','
        << rows.back().k << ',' << (steady ? 1 : 0) << ','
        << metrics.yEnd << ',' << metrics.eEnd << ',' << metrics.uEnd << ','
        << metrics.overshoot << ',' << metrics.settling << '\n';
}

std::vector<Record> runFixed(const Preset& preset, const PlantParams& params,
                             double w, int n) {
    PID pid(preset.kp, preset.ki, preset.kd, preset.dt, preset.uMin, preset.uMax);
    Simulation simulation(preset.type, params, pid, w, 0.0, preset.dt);
    return simulation.runFixedSteps(n).rows;
}

SimResult runModeB(const Preset& preset, const PlantParams& params,
                   double w, double eps, int maxSteps) {
    PID pid(preset.kp, preset.ki, preset.kd, preset.dt, preset.uMin, preset.uMax);
    Simulation simulation(preset.type, params, pid, w, 0.0, preset.dt);
    return simulation.runUntilSteady(eps, maxSteps);
}

/**
 * @brief Прогоняет режим Б для одной пары «уставка, допуск» и пишет сводку.
 * @param preset пресет объекта.
 * @param params коэффициенты объекта.
 * @param w уставка.
 * @param eps допуск по ошибке.
 * @param maxSteps ограничение по числу тактов.
 * @param summary поток сводной таблицы.
 * @param dir каталог для CSV-файлов.
 */
void writeModeBCase(const Preset& preset, const PlantParams& params, double w,
                    double eps, int maxSteps, std::ostream& summary,
                    const std::filesystem::path& dir) {
    const SimResult result = runModeB(preset, params, w, eps, maxSteps);
    std::ostringstream caseName;
    caseName << "modeb_" << preset.key << "_w" << static_cast<int>(w)
             << "_eps" << static_cast<int>(eps * 100.0);
    writeSummaryRow(summary, caseName.str(), preset.key, w, "B",
                    result.rows, result.steady);

    if (std::fabs(eps - 0.1) < 1e-12) {
        std::ostringstream fileName;
        fileName << "modeb_" << preset.key << "_w" << static_cast<int>(w)
                 << "_eps10.csv";
        writeCsvOrThrow(result.rows, dir / fileName.str());
    }
}

/**
 * @brief Прогоняет все допуски режима Б для одной уставки.
 * @param preset пресет объекта.
 * @param params коэффициенты объекта.
 * @param w уставка.
 * @param maxSteps ограничение по числу тактов.
 * @param summary поток сводной таблицы.
 * @param dir каталог для CSV-файлов.
 */
void writeModeBCases(const Preset& preset, const PlantParams& params, double w,
                     int maxSteps, std::ostream& summary,
                     const std::filesystem::path& dir) {
    for (const double eps : kEpsList) {
        writeModeBCase(preset, params, w, eps, maxSteps, summary, dir);
    }
}

std::vector<Record> runFixedGains(const Preset& preset, const PlantParams& params,
                                  double w, int n, double kp, double ki, double kd) {
    PID pid(kp, ki, kd, preset.dt, preset.uMin, preset.uMax);
    Simulation simulation(preset.type, params, pid, w, 0.0, preset.dt);
    return simulation.runFixedSteps(n).rows;
}

void runExamples(const std::string& directory) {
    const std::filesystem::path dir(directory);
    std::filesystem::create_directories(dir);

    std::ofstream summary(dir / "summary.csv");
    if (!summary) {
        throw OutputFileError("cannot create summary.csv");
    }
    writeSummaryHeader(summary);

    for (const Preset& preset : kPresets) {
        const PlantParams params = defaultParams(preset.type);
        for (const double w : {preset.w1, preset.w2}) {
            const auto rows = runFixed(preset, params, w, preset.fixedSteps);
            writeCsvOrThrow(rows, dir / makeName(preset.key, w));
            writeSummaryRow(summary, "fixed", preset.key, w, "A", rows, false);
        }
    }

    // Последовательная настройка на модели 3.8: П -> ПИ -> ПИД.
    const Preset& model38 = kPresets[2];
    const PlantParams params38 = defaultParams(model38.type);
    const double w38 = 2.0;

    const auto tuningP = runFixedGains(model38, params38, w38, 200, 1.0, 0.0, 0.0);
    writeCsvOrThrow(tuningP, dir / "tuning_p.csv");
    writeSummaryRow(summary, "tuning_p", model38.key, w38, "A", tuningP, false);

    const auto tuningPi = runFixedGains(model38, params38, w38, 200, 1.0, 1.0, 0.0);
    writeCsvOrThrow(tuningPi, dir / "tuning_pi.csv");
    writeSummaryRow(summary, "tuning_pi", model38.key, w38, "A", tuningPi, false);

    const auto tuningPid = runFixedGains(model38, params38, w38, 200, 3.0, 2.0, 0.1);
    writeCsvOrThrow(tuningPid, dir / "tuning_pid.csv");
    writeSummaryRow(summary, "tuning_pid", model38.key, w38, "A", tuningPid, false);

    // Последовательная настройка на модели 2.6: П -> ПИ -> ПИД.
    const Preset& model26 = kPresets[1];
    const PlantParams params26 = defaultParams(model26.type);

    const auto tuning26P = runFixedGains(model26, params26, 1.0, 80, 0.5, 0.0, 0.0);
    writeCsvOrThrow(tuning26P, dir / "tuning26_p.csv");
    writeSummaryRow(summary, "tuning26_p", model26.key, 1.0, "A", tuning26P, false);

    const auto tuning26Pi = runFixedGains(model26, params26, 1.0, 80, 0.5, 0.5, 0.0);
    writeCsvOrThrow(tuning26Pi, dir / "tuning26_pi.csv");
    writeSummaryRow(summary, "tuning26_pi", model26.key, 1.0, "A", tuning26Pi, false);

    const auto tuning26Pid = runFixedGains(model26, params26, 1.0, 80, 0.5, 0.5, 0.05);
    writeCsvOrThrow(tuning26Pid, dir / "tuning26_pid.csv");
    writeSummaryRow(summary, "tuning26_pid", model26.key, 1.0, "A", tuning26Pid, false);

    // Настройка модели 1.4: П не даёт статического усиления, нужна И-часть.
    const Preset& model14 = kPresets[0];
    const PlantParams params14 = defaultParams(model14.type);

    const auto tuning14P = runFixedGains(model14, params14, 1.0, 100, 1.0, 0.0, 0.0);
    writeCsvOrThrow(tuning14P, dir / "tuning14_p.csv");
    writeSummaryRow(summary, "tuning14_p", model14.key, 1.0, "A", tuning14P, false);

    const auto tuning14Pi = runFixedGains(model14, params14, 1.0, 100, 1.0, 10.0, 0.0);
    writeCsvOrThrow(tuning14Pi, dir / "tuning14_pi.csv");
    writeSummaryRow(summary, "tuning14_pi", model14.key, 1.0, "A", tuning14Pi, false);

    const auto tuning14Pid = runFixedGains(model14, params14, 1.0, 100, 1.0, 10.0, 0.5);
    writeCsvOrThrow(tuning14Pid, dir / "tuning14_pid.csv");
    writeSummaryRow(summary, "tuning14_pid", model14.key, 1.0, "A", tuning14Pid, false);

    // Режим Б: допуски и защита по числу шагов для разных уставок.
    for (const Preset& preset : kPresets) {
        const PlantParams params = defaultParams(preset.type);
        const int maxSteps = (preset.type == PlantType::NonLinear26) ? 300 : 500;
        for (const double w : {preset.w1, preset.w2}) {
            writeModeBCases(preset, params, w, maxSteps, summary, dir);
        }
    }

    std::cout << "Примеры сохранены в " << dir.string() << '\n'
              << "Сводка: " << (dir / "summary.csv").string() << '\n';
}

void runInteractive() {
    std::cout << "============================================\n"
              << " TMAU-2026 | Практическая работа №3\n"
              << " САУ с ПИД-регулятором | Вариант 4 (as06804)\n"
              << "============================================\n";

    const PlantType type = readPlantType();
    const Preset& preset = presetFor(type);
    const PlantParams params = readParams(type);

    std::cout << "\nНастройка ПИД-регулятора:\n"
              << "1 - пресет (" << preset.kp << " / " << preset.ki << " / " << preset.kd << ")\n"
              << "2 - ввести вручную\n";
    double kp = preset.kp;
    double ki = preset.ki;
    double kd = preset.kd;
    if (readInt("Ваш выбор: ", 1, 2) == 2) {
        kp = readDouble("Kp = ");
        ki = readDouble("Ki = ");
        kd = readDouble("Kd = ");
    }

    double dt = preset.dt;
    double uMin = preset.uMin;
    double uMax = preset.uMax;
    std::cout << "\nШаг квантования и пределы актуатора:\n"
              << "1 - пресет (dt = " << dt << ", u = [" << uMin << "; " << uMax << "])\n"
              << "2 - ввести вручную\n";
    if (readInt("Ваш выбор: ", 1, 2) == 2) {
        dt = readDouble("dt = ");
        while (dt <= 0.0) {
            dt = readDouble("dt должен быть > 0, повторите: ");
        }
        uMin = readDouble("uMin = ");
        uMax = readDouble("uMax = ");
        if (uMin > uMax) {
            std::swap(uMin, uMax);
        }
    }

    PID pid(kp, ki, kd, dt, uMin, uMax);
    std::cout << "\nKp = " << pid.getKp()
              << ", Ki = " << pid.getKi()
              << ", Kd = " << pid.getKd()
              << ", dt = " << pid.getDt() << '\n';

    const double w = readDouble("\nЗадание w = ");
    const double y0 = readDouble("Начальное значение y0 = ");

    std::cout << "\nРежим симуляции:\n"
              << "1 - Режим А: фиксированное число шагов n\n"
              << "2 - Режим Б: до установления |e| < eps\n";
    const int mode = readInt("Ваш выбор (1/2): ", 1, 2);

    Simulation simulation(type, params, pid, w, y0, dt);
    SimResult result;
    if (mode == 2) {
        double eps = readDouble("eps = ");
        while (eps <= 0.0) {
            eps = readDouble("eps должен быть > 0, повторите: ");
        }
        const int maxSteps = readInt("Максимум шагов: ", 1, 1000000);
        result = simulation.runUntilSteady(eps, maxSteps);
    } else {
        const int n = readInt("Число тактов n = ", 0, 1000000);
        result = simulation.runFixedSteps(n);
    }

    std::cout << "\nОбъект: " << makePlant(type, params, y0, dt)->getName() << "\n\n";
    printTable(result.rows, std::cout);

    if (mode == 2) {
        const Record& last = result.rows.back();
        if (result.steady) {
            std::cout << "\nУстановившийся режим достигнут на шаге k = " << last.k
                      << " (t = " << last.t << "), e = " << last.e << '\n';
        } else {
            std::cout << "\nЗа " << last.k << " шагов режим не достигнут, e = " << last.e << '\n';
        }
    }

    if (saveCsv(result.rows, "results.csv")) {
        std::cout << "\nРезультаты сохранены в results.csv\n"
                  << "График: python src/plot.py results.csv result.png \""
                  << makePlant(type, params, y0, dt)->getName() << "\"\n";
    } else {
        std::cerr << "\nНе удалось записать results.csv\n";
    }
}

void printUsage() {
    std::cout << "Использование:\n"
              << "  task_03                 интерактивный режим\n"
              << "  task_03 --examples [dir] сгенерировать CSV для отчёта\n"
              << "  task_03 --help          эта справка\n";
}

} // namespace

/**
 * @brief Точка входа.
 * @param argc число аргументов командной строки.
 * @param argv значения аргументов.
 * @return 0 при успехе, 1 при ошибке.
 */
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    try {
        if (argc == 1) {
            runInteractive();
        } else if (argc >= 2 && std::string(argv[1]) == "--examples") {
            const std::string directory = (argc >= 3) ? argv[2] : "build/examples";
            runExamples(directory);
        } else if (argc == 2 && std::string(argv[1]) == "--help") {
            printUsage();
        } else {
            printUsage();
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
