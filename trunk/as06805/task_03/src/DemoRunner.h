#pragma once

#include <filesystem>
#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

#include "CsvExporter.h"

namespace tmau::control {

/**
 * @file DemoRunner.h
 * @brief Набор демонстрационных сценариев и генерация данных для отчёта.
 */

/**
 * @brief Ошибка выполнения демонстрационных сценариев.
 */
class DemoError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Описание одного демонстрационного прогона.
 */
struct DemoScenario {
    std::string name;                 ///< Имя сценария и CSV-файла.
    PlantKind plant = PlantKind::LinearSecondOrder;  ///< Объект.
    SimulationMode mode = SimulationMode::FixedSteps;///< Режим.
    ControllerLaw law = ControllerLaw::PID;          ///< Закон регулирования.
    PidGains gains{};                 ///< Коэффициенты.
    double setpoint = 1.0;            ///< Задание.
    int steps = 150;                  ///< Шаги режима А.
    double epsilon = 0.01;            ///< Порог режима Б.
    int settleHold = 5;               ///< Подтверждение установления.
    int maxSteps = 3000;              ///< Лимит режима Б.
    double sampleTime = 1.0;          ///< Шаг квантования.
    double uMin = 0.0;                ///< Нижняя граница u.
    double uMax = 10.0;               ///< Верхняя граница u.
};

/**
 * @brief Сформировать полный список сценариев для отчёта.
 *
 * Включает переходные процессы при трёх заданиях для каждого объекта,
 * сравнение P/PI/PID, примеры режима Б и серии шагов настройки Kp, Ki, Kd.
 * @return Вектор сценариев в порядке выполнения.
 */
std::vector<DemoScenario> buildDemoScenarios();

/**
 * @brief Выполнить демонстрационные сценарии и сохранить CSV.
 */
class DemoRunner {
public:
    /**
     * @brief Создать исполнитель демонстрации.
     * @param outputDirectory Каталог для CSV-файлов.
     */
    explicit DemoRunner(std::filesystem::path outputDirectory);

    /**
     * @brief Выполнить все сценарии.
     * @param log Поток для журнала выполнения.
     * @return Сводные записи по каждому сценарию.
     * @throws DemoError При ошибке записи файлов.
     */
    std::vector<SummaryRecord> run(std::ostream& log) const;

private:
    std::filesystem::path outputDirectory_;
};

}  // namespace tmau::control
