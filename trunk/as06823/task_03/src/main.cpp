/**
 * @mainpage Дискретный ПИД-регулятор
 *
 * @section introduction Описание проекта
 *
 * Программная реализация дискретного ПИД-регулятора
 * для исследования трёх объектов управления.
 *
 * Программа позволяет выбирать объект управления,
 * задавать коэффициенты регулятора, выполнять моделирование
 * и анализировать полученные результаты.
 *
 * @section models Математические модели
 *
 * В программе реализованы следующие объекты:
 *
 * - Модель 1.6 — линейная дискретная модель третьего порядка.
 * - Модель 2.8 — нелинейная дискретная модель.
 * - Модель 3.10 — непрерывная модель, решаемая методом Эйлера.
 *
 * @section controller ПИД-регулятор
 *
 * Регулятор реализован в дискретной приращённой форме.
 * Предусмотрено ограничение управляющего воздействия.
 *
 * @section architecture Архитектура программы
 *
 * Основные компоненты:
 *
 * - PIDController — реализация ПИД-регулятора.
 * - Plant — базовый интерфейс объектов управления.
 * - Model16, Model28, Model310 — реализации математических моделей.
 * - Simulation — организация процесса моделирования.
 * - ResultExporter — вывод и сохранение результатов.
 *
 * @section visualization Визуализация
 *
 * Для анализа переходных процессов предусмотрены два Python-скрипта:
 *
 * - plot_result.py — построение графиков по результатам C++-программы.
 * - generate_demo_plots.py — создание демонстрационных графиков.
 *
 * Примеры переходных процессов:
 *
 * @image html example_model16_pid.png "Модель 1.6"
 * @image html example_model28_pid.png "Модель 2.8"
 * @image html example_model310_pid.png "Модель 3.10"
 * @image html example_all_models_comparison.png "Сравнение моделей"
 *
 * @section testing Тестирование
 *
 * Для автоматизированной проверки используются Google Test.
 *
 * @section documentation Документация
 *
 * Документация сформирована средствами Doxygen.
 */

#include "PIDController.h"
#include "Plant.h"
#include "Simulation.h"
#include "ResultExporter.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/**
 * @brief Специализированная ошибка пользовательского приложения.
 *
 * Используется для ошибок чтения пользовательского ввода,
 * определения каталогов и настройки сценария моделирования.
 */
class ApplicationError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Определяет корневой каталог task_03.
 * @return Абсолютный путь к корневому каталогу проекта.
 * @throws ApplicationError Если каталог проекта определить не удалось.
 */
std::filesystem::path findProjectRoot() {
    const std::vector<std::filesystem::path> starts = {
        std::filesystem::current_path(),
        std::filesystem::path(__FILE__).parent_path()
    };

    for (const auto& start : starts) {
        for (auto folder = start;
             !folder.empty();
             folder = folder.parent_path()) {

            if (folder.filename() == "task_03" ||
                (std::filesystem::exists(
                     folder / "src" / "PIDController.h") &&
                 std::filesystem::exists(
                     folder / "src" / "main.cpp"))) {
                return std::filesystem::absolute(folder);
            }

            if (folder.parent_path() == folder) {
                break;
            }
        }
    }

    throw ApplicationError(
        "Не удалось определить каталог task_03."
    );
}

/**
 * @brief Читает строку из консоли.
 * @param prompt Текст приглашения к вводу.
 * @return Введённая строка.
 * @throws ApplicationError Если чтение из консоли завершилось ошибкой.
 */
std::string readLine(const std::string& prompt) {
    std::cout << prompt;

    std::string line;

    if (!std::getline(std::cin, line)) {
        throw ApplicationError(
            "Ошибка чтения данных из консоли."
        );
    }

    return line;
}

/**
 * @brief Читает конечное вещественное число.
 * @param prompt Текст приглашения к вводу.
 * @param defaultValue Значение по умолчанию.
 * @return Введённое или стандартное значение.
 */
double readDouble(
    const std::string& prompt,
    double defaultValue
) {
    while (true) {
        std::cout << prompt
                  << " [" << defaultValue << "]: ";

        std::string line;

        if (!std::getline(std::cin, line)) {
            throw ApplicationError(
                "Ошибка чтения числа."
            );
        }

        if (line.empty()) {
            return defaultValue;
        }

        std::istringstream input(line);

        if (double value = 0.0; input >> value) {
            input >> std::ws;

            if (input.eof() && std::isfinite(value)) {
                return value;
            }
        }

        std::cout << "Введите корректное конечное число.\n";
    }
}

/**
 * @brief Читает неотрицательное целое число.
 * @param prompt Текст приглашения к вводу.
 * @param defaultValue Значение по умолчанию.
 * @return Введённое или стандартное значение.
 */
std::size_t readSize(
    const std::string& prompt,
    std::size_t defaultValue
) {
    while (true) {
        std::cout << prompt
                  << " [" << defaultValue << "]: ";

        std::string line;

        if (!std::getline(std::cin, line)) {
            throw ApplicationError(
                "Ошибка чтения целого числа."
            );
        }

        if (line.empty()) {
            return defaultValue;
        }

        std::istringstream input(line);

        if (long long value = -1; input >> value) {
            input >> std::ws;

            if (input.eof() && value >= 0) {
                return static_cast<std::size_t>(value);
            }
        }

        std::cout << "Введите неотрицательное целое число.\n";
    }
}

/**
 * @brief Читает выбор из ограниченного диапазона.
 * @param prompt Текст приглашения к вводу.
 * @param minimum Минимальное допустимое значение.
 * @param maximum Максимальное допустимое значение.
 * @return Выбранное значение.
 */
std::size_t readChoice(
    const std::string& prompt,
    std::size_t minimum,
    std::size_t maximum
) {
    while (true) {
        if (const std::size_t choice = readSize(prompt, minimum);
            choice >= minimum && choice <= maximum) {
            return choice;
        }

        std::cout << "Допустимый диапазон: "
                  << minimum << "–" << maximum << ".\n";
    }
}

/**
 * @brief Возвращает краткое обозначение объекта в имени файла.
 * @param type Тип выбранной математической модели.
 * @return Обозначение модели.
 * @throws ApplicationError Если передан неизвестный тип модели.
 */
std::string plantFileName(PlantType type) {
    switch (type) {
        case PlantType::Model16:
            return "model16";

        case PlantType::Model28:
            return "model28";

        case PlantType::Model310:
            return "model310";

        default:
            throw ApplicationError(
                "Неизвестный тип объекта."
            );
    }
}

/**
 * @brief Формирует часть имени файла из числа.
 * @param value Числовое значение.
 * @return Строка, пригодная для имени файла.
 */
std::string filenameNumber(double value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << value;

    std::string result = stream.str();

    while (!result.empty() && result.back() == '0') {
        result.pop_back();
    }

    if (!result.empty() && result.back() == '.') {
        result.pop_back();
    }

    std::replace(
        result.begin(),
        result.end(),
        '.',
        '_'
    );

    std::replace(
        result.begin(),
        result.end(),
        '-',
        'm'
    );

    return result;
}

/**
 * @brief Определяет вид регулятора по его коэффициентам.
 * @param config Конфигурация ПИД-регулятора.
 * @return Обозначение P, PI или PID.
 */
std::string controllerName(const PIDConfig& config) {
    if (config.ki == 0.0 && config.kd == 0.0) {
        return "P";
    }

    if (config.kd == 0.0) {
        return "PI";
    }

    return "PID";
}

/**
 * @brief Создаёт выбранную модель с параметрами пользователя.
 * @param type Тип объекта управления.
 * @param dt Шаг дискретизации.
 * @return Указатель на созданный объект управления.
 * @throws ApplicationError Если передан неизвестный тип модели.
 */
std::unique_ptr<Plant> configurePlant(
    PlantType type,
    double dt
) {
    std::cout << "\nИспользовать стандартные параметры модели?\n";
    std::cout << "1. Да\n";
    std::cout << "2. Ввести самостоятельно\n";

    const bool custom = readChoice(
        "Ваш выбор",
        1,
        2
    ) == 2;

    switch (type) {
        case PlantType::Model16: {
            Model16Config config;

            if (custom) {
                std::cout << "\nModel 1.6\n";

                config.a1 = readDouble("a1", config.a1);
                config.a2 = readDouble("a2", config.a2);
                config.a3 = readDouble("a3", config.a3);
                config.b = readDouble("b", config.b);
            }

            return std::make_unique<Model16>(config);
        }

        case PlantType::Model28: {
            Model28Config config;

            if (custom) {
                std::cout << "\nModel 2.8\n";

                config.a = readDouble("a", config.a);
                config.b = readDouble("b", config.b);
                config.c = readDouble("c", config.c);
            }

            return std::make_unique<Model28>(config);
        }

        case PlantType::Model310: {
            Model310Config config;
            config.dt = dt;

            if (custom) {
                std::cout << "\nModel 3.10\n";

                config.a = readDouble("a", config.a);
                config.b = readDouble("b", config.b);
            }

            return std::make_unique<Model310>(config);
        }

        default:
            throw ApplicationError(
                "Неизвестный тип объекта."
            );
    }
}

/**
 * @brief Настраивает вид П-, ПИ- или ПИД-регулятора.
 * @param dt Шаг дискретизации.
 * @return Заполненная конфигурация регулятора.
 */
PIDConfig configurePID(double dt) {
    PIDConfig config;
    config.dt = dt;

    std::cout << "\n========================================\n";
    std::cout << "           ВИД РЕГУЛЯТОРА\n";
    std::cout << "========================================\n";
    std::cout << "1. P-регулятор\n";
    std::cout << "2. PI-регулятор\n";
    std::cout << "3. PID-регулятор\n";

    const std::size_t type = readChoice(
        "Ваш выбор",
        1,
        3
    );

    config.kp = readDouble("Kp", 1.0);

    config.ki = type >= 2
        ? readDouble("Ki", 0.1)
        : 0.0;

    config.kd = type == 3
        ? readDouble("Kd", 0.01)
        : 0.0;

    std::cout << "\nОграничения исполнительного устройства:\n";

    config.minOutput = readDouble(
        "Минимальное управление",
        0.0
    );

    config.maxOutput = readDouble(
        "Максимальное управление",
        100.0
    );

    return config;
}

/**
 * @brief Позволяет выбрать одну или три заданные температуры.
 * @return Список заданных температур.
 */
std::vector<double> chooseSetpoints() {
    std::cout << "\n========================================\n";
    std::cout << "          ЗАДАННАЯ ТЕМПЕРАТУРА\n";
    std::cout << "========================================\n";
    std::cout << "1. Одна температура\n";
    std::cout << "2. Сравнить 10, 20 и 30 градусов\n";

    if (const std::size_t choice = readChoice(
            "Ваш выбор",
            1,
            2
        ); choice == 2) {
        return {10.0, 20.0, 30.0};
    }

    std::cout << "\n1. 10 градусов\n";
    std::cout << "2. 20 градусов\n";
    std::cout << "3. 30 градусов\n";
    std::cout << "4. Ввести своё значение\n";

    switch (const std::size_t temperatureChoice = readChoice(
                "Ваш выбор",
                1,
                4
            ); temperatureChoice) {
        case 1:
            return {10.0};

        case 2:
            return {20.0};

        case 3:
            return {30.0};

        default:
            return {
                readDouble("Заданная температура", 20.0)
            };
    }
}

/**
 * @brief Настраивает режим симуляции.
 * @return Конфигурация моделирования.
 */
SimulationConfig configureSimulation() {
    SimulationConfig config;

    std::cout << "\n========================================\n";
    std::cout << "          РЕЖИМ СИМУЛЯЦИИ\n";
    std::cout << "========================================\n";
    std::cout << "1. Режим A — фиксированное количество шагов\n";
    std::cout << "2. Режим Б — до достижения точности\n";

    if (const std::size_t choice = readChoice(
            "Ваш выбор",
            1,
            2
        ); choice == 1) {
        config.mode = SimulationMode::FixedSteps;
        config.steps = readSize(
            "Количество шагов",
            100
        );
    }
    else {
        config.mode = SimulationMode::UntilTolerance;

        config.tolerance = readDouble(
            "Допустимая ошибка epsilon",
            0.01
        );

        config.maxSteps = readSize(
            "Максимальное количество шагов",
            10000
        );

        config.settlingSamples = readSize(
            "Количество последовательных шагов в допуске",
            5
        );
    }

    return config;
}

/**
 * @brief Выводит сводку результатов.
 * @param result Результат моделирования.
 * @param setpoint Заданное значение.
 */
void printSummary(
    const SimulationResult& result,
    double setpoint
) {
    const auto& last = result.lastPoint();

    std::cout << "\n========================================\n";
    std::cout << "             ИТОГИ СИМУЛЯЦИИ\n";
    std::cout << "========================================\n";
    std::cout << "Задание: " << setpoint << '\n';
    std::cout << "Число шагов: " << result.stepsExecuted() << '\n';

    std::cout << "Температура с регулятором: "
              << last.temperature << '\n';

    std::cout << "Температура без регулятора: "
              << last.openLoopTemperature << '\n';

    std::cout << "Итоговая ошибка: " << last.error << '\n';
    std::cout << "Управление: " << last.control << '\n';

    switch (result.stopReason) {
        case SimulationStopReason::FixedStepCountReached:
            std::cout << "Остановка: завершено заданное число шагов.\n";
            break;

        case SimulationStopReason::ToleranceReached:
            std::cout << "Остановка: достигнута заданная точность.\n";
            break;

        case SimulationStopReason::MaximumStepsReached:
            std::cout << "Остановка: достигнут предел числа шагов.\n";
            break;
    }
}

/**
 * @brief Основной сценарий приложения.
 */
void runApplication() {
    std::cout << "\n============================================\n";
    std::cout << "       СИСТЕМА АВТОМАТИЧЕСКОГО УПРАВЛЕНИЯ\n";
    std::cout << "                 ПИД-РЕГУЛЯТОР\n";
    std::cout << "============================================\n";

    std::cout << "\nВыберите объект управления:\n";
    std::cout << "1. Model 1.6 — линейная модель\n";
    std::cout << "2. Model 2.8 — нелинейная модель\n";
    std::cout << "3. Model 3.10 — дифференциальная модель\n";

    const auto plantType = static_cast<PlantType>(
        readChoice("Ваш выбор", 1, 3)
    );

    const double dt = readDouble(
        "\nШаг дискретизации dt",
        0.1
    );

    if (dt <= 0.0) {
        throw ApplicationError(
            "Шаг дискретизации должен быть положительным."
        );
    }

    auto plant = configurePlant(plantType, dt);

    std::cout << "\nВыбран объект: "
              << plant->name() << '\n';

    const PIDConfig pidConfig = configurePID(dt);

    Simulation simulation(
        std::move(plant),
        pidConfig
    );

    const auto setpoints = chooseSetpoints();

    SimulationConfig baseConfig = configureSimulation();

    baseConfig.initialTemperature = readDouble(
        "\nНачальная температура",
        0.0
    );

    baseConfig.disturbance = readDouble(
        "Внешнее возмущение",
        0.0
    );

    baseConfig.openLoopControl = readDouble(
        "Постоянное управление без регулятора",
        1.0
    );

    const auto projectRoot = findProjectRoot();

    const auto resultDirectory =
        projectRoot / "build" / "results";

    std::filesystem::create_directories(resultDirectory);

    std::cout << "\nРезультаты будут сохранены в: "
              << resultDirectory << '\n';

    const std::string plantName = plantFileName(plantType);
    const std::string regulator = controllerName(pidConfig);

    for (const double setpoint : setpoints) {
        std::cout << "\n\n============================================\n";
        std::cout << "        ЭКСПЕРИМЕНТ: " << setpoint << " °C\n";
        std::cout << "============================================\n";

        SimulationConfig config = baseConfig;
        config.setpoint = setpoint;

        const SimulationResult result =
            simulation.run(config);

        ResultExporter::printTable(result, std::cout, 4);
        printSummary(result, setpoint);

        const std::string filename =
            "results_" + plantName + "_" + regulator +
            "_T" + filenameNumber(setpoint) + ".csv";

        const auto csvPath = resultDirectory / filename;

        ResultExporter::exportCSV(result, csvPath);

        std::cout << "\nCSV сохранён: " << csvPath << '\n';
    }

    std::cout << "\n============================================\n";
    std::cout << "       МОДЕЛИРОВАНИЕ ЗАВЕРШЕНО\n";
    std::cout << "============================================\n";

    std::cout << "\nДля построения графиков запустите:\n";
    std::cout << "python \""
              << (projectRoot / "src" / "plot_result.py")
              << "\"\n";
}

/**
 * @brief Точка входа в приложение.
 * @return 0 при успешном выполнении, 1 при ошибке.
 */
int main() {
    try {
        runApplication();
    }
    catch (const std::exception& exception) {
        std::cerr << "\nОШИБКА: "
                  << exception.what()
                  << '\n';

        return 1;
    }

    return 0;
}