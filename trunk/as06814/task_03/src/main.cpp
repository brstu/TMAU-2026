/**
 * @file main.cpp
 * @brief Точка входа программы практической работы №3 (Вариант 14).
 *
 * Программа поддерживает два способа задания параметров:
 *  - интерактивный (без аргументов командной строки);
 *  - неинтерактивный (через аргументы командной строки), который используется
 *    в run_all.bat для автоматической генерации CSV-файлов.
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "models.h"
#include "pid_regulator.h"
#include "simulator.h"

namespace {

/**
 * @class AppError
 * @brief Собственное исключение для ошибок разбора и проверки параметров запуска.
 * @details Используется вместо std::runtime_error, чтобы отделить ошибки
 *          пользовательского ввода от прочих исключений стандартной библиотеки.
 */
class AppError : public std::runtime_error {
public:
    /**
     * @brief Создаёт исключение с понятным пользователю текстом.
     * @param message Текст ошибки.
     */
    explicit AppError(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @struct Options
 * @brief Полный набор параметров запуска симуляции.
 */
struct Options {
    int plant = 1;                                  ///< Номер объекта управления (1..3).
    SimulationMode mode = SimulationMode::FixedSteps; ///< Режим симуляции.
    int steps = 100;                                ///< Число шагов (режим А) или верхний предел (режим Б).
    double dt = 0.1;                                ///< Шаг квантования, с.
    double setpoint = 5.0;                          ///< Задающее значение w.
    double initialOutput = 0.0;                     ///< Начальное значение выхода объекта.
    double epsilon = 0.05;                          ///< Допуск |e| для режима Б.
    int hold = 5;                                   ///< Число тактов удержания ошибки в коридоре.
    double kp = 2.0;                                ///< Пропорциональный коэффициент.
    double ki = 0.5;                                ///< Интегральный коэффициент.
    double kd = 0.05;                               ///< Дифференциальный коэффициент.
    double uMin = -10.0;                            ///< Нижняя граница управления.
    double uMax = 10.0;                             ///< Верхняя граница управления.
    std::string output = "simulation_results.csv";  ///< Путь к CSV-файлу.
    bool printTable = true;                         ///< Печатать ли таблицу в консоль.
    bool help = false;                              ///< Запрошена ли справка.
};

/** @brief Возвращает человекочитаемое имя объекта управления. */
std::string plantName(int plant) {
    switch (plant) {
        case 1: return "Model 1.4 (линейная дискретная)";
        case 2: return "Model 2.8 (нелинейная)";
        case 3: return "Model 3.2 (дифференциальная)";
        default: return "неизвестный объект";
    }
}

/** @brief Возвращает человекочитаемое имя режима симуляции. */
std::string modeName(SimulationMode mode) {
    return mode == SimulationMode::FixedSteps
               ? "А (фиксированное число шагов)"
               : "Б (до достижения заданной точности)";
}

/** @brief Печатает справку по аргументам командной строки. */
void printHelp() {
    std::cout
        << "Использование: task_03 [параметры]\n\n"
        << "Без параметров программа запускается в интерактивном режиме.\n\n"
        << "Параметры:\n"
        << "  --plant <1|2|3>     объект управления (по умолчанию 1)\n"
        << "  --mode <a|b>        режим симуляции (по умолчанию a)\n"
        << "  --steps <n>         число шагов режима А / предел режима Б\n"
        << "  --setpoint <w>      задающее значение (по умолчанию 5.0)\n"
        << "  --epsilon <eps>     допуск |e| для режима Б (по умолчанию 0.05)\n"
        << "  --hold <m>          тактов удержания ошибки для режима Б (по умолчанию 5)\n"
        << "  --dt <dt>           шаг квантования (по умолчанию 0.1)\n"
        << "  --kp <Kp>           пропорциональный коэффициент (по умолчанию 2.0)\n"
        << "  --ki <Ki>           интегральный коэффициент (по умолчанию 0.5)\n"
        << "  --kd <Kd>           дифференциальный коэффициент (по умолчанию 0.05)\n"
        << "  --u-min <umin>      нижняя граница управления (по умолчанию -10.0)\n"
        << "  --u-max <umax>      верхняя граница управления (по умолчанию 10.0)\n"
        << "  --initial <y0>      начальное значение выхода (по умолчанию 0.0)\n"
        << "  --output <file>     путь к CSV-файлу (по умолчанию simulation_results.csv)\n"
        << "  --no-table          не печатать таблицу результатов в консоль\n"
        << "  --help              показать эту справку\n";
}

/**
 * @brief Убирает управляющие символы, чтобы строку можно было безопасно печатать.
 * @param text Исходная строка, возможно, содержащая пользовательские данные.
 * @return Строка без переводов строк и прочих управляющих символов.
 */
std::string sanitizeForConsole(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (const char symbol : text) {
        const auto code = static_cast<unsigned char>(symbol);
        const bool isPrintable = code >= 0x20U && code != 0x7FU;
        result.push_back(isPrintable ? symbol : ' ');
    }
    return result;
}

/** @brief Преобразует строку в double и сообщает об ошибке. */
double toDouble(const std::string& text, const std::string& option) {
    std::size_t consumed = 0;
    double value = 0.0;
    try {
        value = std::stod(text, &consumed);
    } catch (const std::exception&) {
        throw AppError("Некорректное значение для " + option + ": " + text);
    }
    if (consumed != text.size() || !std::isfinite(value)) {
        throw AppError("Некорректное значение для " + option + ": " + text);
    }
    return value;
}

/** @brief Преобразует строку в int и сообщает об ошибке. */
int toInt(const std::string& text, const std::string& option) {
    std::size_t consumed = 0;
    int value = 0;
    try {
        value = std::stoi(text, &consumed);
    } catch (const std::exception&) {
        throw AppError("Некорректное значение для " + option + ": " + text);
    }
    if (consumed != text.size()) {
        throw AppError("Некорректное значение для " + option + ": " + text);
    }
    return value;
}

/** @brief Разбирает обозначение режима симуляции. */
SimulationMode parseMode(const std::string& value) {
    if (value == "a" || value == "A" || value == "1") {
        return SimulationMode::FixedSteps;
    }
    if (value == "b" || value == "B" || value == "2") {
        return SimulationMode::SteadyTolerance;
    }
    throw AppError("Режим должен быть a или b: " + value);
}

/**
 * @brief Применяет параметр командной строки, требующий значения.
 * @param name Имя параметра (например, --kp).
 * @param value Текстовое значение параметра.
 * @param options Заполняемая структура параметров.
 * @param stepsSpecified Признак явного задания числа шагов.
 */
void applyValueOption(const std::string& name, const std::string& value, Options& options,
                      bool& stepsSpecified) {
    if (name == "--plant") {
        options.plant = toInt(value, name);
    } else if (name == "--mode") {
        options.mode = parseMode(value);
    } else if (name == "--steps") {
        options.steps = toInt(value, name);
        stepsSpecified = true;
    } else if (name == "--setpoint") {
        options.setpoint = toDouble(value, name);
    } else if (name == "--initial") {
        options.initialOutput = toDouble(value, name);
    } else if (name == "--epsilon") {
        options.epsilon = toDouble(value, name);
    } else if (name == "--hold") {
        options.hold = toInt(value, name);
    } else if (name == "--dt") {
        options.dt = toDouble(value, name);
    } else if (name == "--kp") {
        options.kp = toDouble(value, name);
    } else if (name == "--ki") {
        options.ki = toDouble(value, name);
    } else if (name == "--kd") {
        options.kd = toDouble(value, name);
    } else if (name == "--u-min") {
        options.uMin = toDouble(value, name);
    } else if (name == "--u-max") {
        options.uMax = toDouble(value, name);
    } else if (name == "--output") {
        options.output = value;
    } else {
        throw AppError("Неизвестный параметр: " + name);
    }
}

/** @brief Разбирает аргументы командной строки. */
Options parseArguments(const std::vector<std::string>& args) {
    Options options;
    bool stepsSpecified = false;

    std::size_t index = 0;
    while (index < args.size()) {
        const std::string& arg = args[index];
        if (arg == "--help" || arg == "-h") {
            options.help = true;
            ++index;
            continue;
        }
        if (arg == "--no-table") {
            options.printTable = false;
            ++index;
            continue;
        }
        if (index + 1 >= args.size()) {
            throw AppError("Для параметра " + arg + " не задано значение");
        }
        applyValueOption(arg, args[index + 1], options, stepsSpecified);
        index += 2;
    }

    if (!stepsSpecified && options.mode == SimulationMode::SteadyTolerance) {
        options.steps = 1000;
    }
    return options;
}

/** @brief Читает строку из stdin с подсказкой и значением по умолчанию. */
std::string readString(const std::string& prompt, const std::string& defaultValue) {
    std::cout << prompt;
    if (!defaultValue.empty()) {
        std::cout << " [" << defaultValue << "]";
    }
    std::cout << ": ";
    std::string line;
    std::getline(std::cin, line);
    if (line.empty()) {
        return defaultValue;
    }
    return line;
}

/** @brief Читает целое число из stdin с подсказкой и значением по умолчанию. */
int readInt(const std::string& prompt, int defaultValue) {
    const std::string line = readString(prompt, std::to_string(defaultValue));
    return toInt(line, prompt);
}

/** @brief Читает число с плавающей точкой из stdin. */
double readDouble(const std::string& prompt, double defaultValue) {
    std::ostringstream oss;
    oss << defaultValue;
    const std::string line = readString(prompt, oss.str());
    return toDouble(line, prompt);
}

/** @brief Интерактивный ввод параметров симуляции. */
Options readInteractiveOptions() {
    Options options;

    std::cout << "=== Практическая работа №3: ПИД-регулятор (Вариант 14) ===\n";
    std::cout << "1 - Линейная модель 1.4\n";
    std::cout << "2 - Нелинейная модель 2.8\n";
    std::cout << "3 - Дифференциальная модель 3.2\n";
    options.plant = readInt("Выберите объект управления", 3);
    if (options.plant < 1 || options.plant > 3) {
        throw AppError("Номер объекта должен быть 1, 2 или 3");
    }

    std::cout << "1 - Режим А (фиксированное число шагов n)\n";
    std::cout << "2 - Режим Б (до достижения точности epsilon)\n";
    switch (readInt("Выберите режим симуляции", 1)) {
        case 1:
            options.mode = SimulationMode::FixedSteps;
            options.steps = readInt("Введите количество шагов n", 120);
            break;
        case 2:
            options.mode = SimulationMode::SteadyTolerance;
            options.epsilon = readDouble("Введите допуск ошибки epsilon", 0.05);
            options.hold = readInt("Введите число тактов удержания", 5);
            options.steps = readInt("Введите максимальное число шагов", 1000);
            break;
        default:
            throw AppError("Номер режима должен быть 1 или 2");
    }

    options.setpoint = readDouble("Введите задающее значение w", 5.0);
    options.initialOutput = readDouble("Введите начальное значение выхода y0", 0.0);
    options.dt = readDouble("Введите шаг квантования dt", 0.1);
    options.kp = readDouble("Введите коэффициент Kp", 2.0);
    options.ki = readDouble("Введите коэффициент Ki", 0.5);
    options.kd = readDouble("Введите коэффициент Kd", 0.05);
    options.uMin = readDouble("Введите нижнюю границу управления u_min", -10.0);
    options.uMax = readDouble("Введите верхнюю границу управления u_max", 10.0);
    options.output = readString("Введите имя CSV-файла", "simulation_results.csv");
    return options;
}

/** @brief Проверяет корректность параметров и выбрасывает исключение при ошибке. */
void validateOptions(const Options& options) {
    if (options.plant < 1 || options.plant > 3) {
        throw AppError("Номер объекта должен быть 1, 2 или 3");
    }
    if (options.steps < 1) {
        throw AppError("Количество шагов должно быть положительным");
    }
    if (!(options.dt > 0.0)) {
        throw AppError("Шаг квантования dt должен быть больше нуля");
    }
    if (!(options.uMin < options.uMax)) {
        throw AppError("Требуется u_min < u_max");
    }
    if (options.mode == SimulationMode::SteadyTolerance) {
        if (!(options.epsilon > 0.0)) {
            throw AppError("Допуск epsilon должен быть больше нуля");
        }
        if (options.hold < 1) {
            throw AppError("Число тактов удержания должно быть положительным");
        }
    }
    if (options.output.empty()) {
        throw AppError("Имя CSV-файла не может быть пустым");
    }
}

/** @brief Создаёт объект управления по номеру варианта. */
std::unique_ptr<IPlant> makePlant(int plant) {
    switch (plant) {
        case 1:
            return std::make_unique<LinearModel1_4>(0.8, 0.2);
        case 2:
            return std::make_unique<NonlinearModel2_8>(0.5, 0.3, 0.1);
        case 3:
            return std::make_unique<DiffModel3_2>(0.5);
        default:
            throw AppError("Неизвестный объект управления");
    }
}

/** @brief Печатает результаты симуляции в виде строгой таблицы. */
void printTable(const std::vector<LoopRecord>& records) {
    std::cout << "\n--- Результаты симуляции ---\n";
    std::cout << "Step | Time  | Setpoint | Output  | Error   | Control\n";
    std::cout << "------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(4);
    for (const auto& rec : records) {
        std::cout << std::setw(4) << rec.step << " | "
                  << std::setw(5) << rec.time << " | "
                  << std::setw(8) << rec.setpoint << " | "
                  << std::setw(8) << rec.output << " | "
                  << std::setw(8) << rec.error << " | "
                  << std::setw(8) << rec.control << "\n";
    }
}

/** @brief Печатает краткую сводку по результатам симуляции. */
void printSummary(const Options& options, const std::vector<LoopRecord>& records,
                  const Simulator& simulator) {
    double maxControl = -std::numeric_limits<double>::infinity();
    double minControl = std::numeric_limits<double>::infinity();
    for (const auto& rec : records) {
        maxControl = std::max(maxControl, rec.control);
        minControl = std::min(minControl, rec.control);
    }

    const LoopRecord& last = records.back();
    std::cout << "\n--- Сводка ---\n";
    std::cout << "Объект:            " << plantName(options.plant) << "\n";
    std::cout << "Режим:             " << modeName(options.mode) << "\n";
    std::cout << "Уставка w:         " << options.setpoint << "\n";
    std::cout << "Коэффициенты:      Kp=" << options.kp << ", Ki=" << options.ki
              << ", Kd=" << options.kd << "\n";
    std::cout << "Шаг dt:            " << options.dt << " с\n";
    std::cout << "Ограничение u:     [" << options.uMin << "; " << options.uMax << "]\n";
    std::cout << "Выполнено шагов:   " << (records.size() - 1) << "\n";
    std::cout << "Конечное время:    " << last.time << " с\n";
    std::cout << "Конечный выход:    " << last.output << "\n";
    std::cout << "Конечная ошибка:   " << last.error << "\n";
    std::cout << "Диапазон u:        [" << minControl << "; " << maxControl << "]\n";
    if (options.mode == SimulationMode::SteadyTolerance) {
        std::cout << "Установившийся режим: "
                  << (simulator.steadyStateReached() ? "достигнут" : "не достигнут")
                  << " (|e| <= " << options.epsilon << ")\n";
    }
    std::cout << "CSV-файл:          " << sanitizeForConsole(options.output) << "\n"; // NOSONAR: значение очищено sanitizeForConsole()
}

} // namespace

/**
 * @brief Точка входа программы.
 * @param argc Количество аргументов командной строки.
 * @param argv Массив аргументов командной строки.
 * @return 0 при успешном завершении, 1 при ошибке.
 */
int main(int argc, char* argv[]) {
    try {
        const std::vector<std::string> args(argv + 1, argv + argc);
        const bool interactive = args.empty();
        Options options = interactive ? readInteractiveOptions() : parseArguments(args);

        if (options.help) {
            printHelp();
            return 0;
        }

        validateOptions(options);

        auto plant = makePlant(options.plant);
        PidRegulator pid(options.kp, options.ki, options.kd, options.dt);
        pid.setLimits(options.uMin, options.uMax);

        Simulator simulator(*plant, pid);

        SimulationConfig config;
        config.mode = options.mode;
        config.maxSteps = options.steps;
        config.dt = options.dt;
        config.setpoint = options.setpoint;
        config.initialOutput = options.initialOutput;
        config.tolerance = options.epsilon;
        config.steadyHoldSteps = options.hold;

        const std::vector<LoopRecord> records = simulator.run(config);
        if (records.empty()) {
            std::cerr << "Ошибка: симуляция не вернула ни одной записи.\n";
            return 1;
        }

        if (options.printTable) {
            printTable(records);
        }

        if (!simulator.exportToCsv(options.output, records)) {
            std::cerr << "Ошибка: не удалось открыть файл " << sanitizeForConsole(options.output) << "\n"; // NOSONAR: значение очищено sanitizeForConsole()
            return 1;
        }

        printSummary(options, records, simulator);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << sanitizeForConsole(error.what()) << "\n";
        std::cerr << "Запустите task_03 --help для просмотра параметров.\n";
        return 1;
    }
}
