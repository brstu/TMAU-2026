/**
 * @file ControlLoopEngine.hpp
 * @brief Движок моделирования замкнутого контура САУ (Режим А и Режим Б).
 */

#pragma once

#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "DiscretePid.hpp"
#include "IPlant.hpp"

namespace tmau::as06811 {

/**
 * @enum StopCriterion
 * @brief Критерий завершения моделирования замкнутой САУ.
 */
enum class StopCriterion {
    /** @brief Режим А: выполнение ровно N дискретных тактов. */
    ByCount = 1,
    /** @brief Режим Б: остановка при удержании |e| <= epsilon. */
    ByAccuracy = 2
};

/**
 * @struct LoopSettings
 * @brief Конфигурация расчёта замкнутого контура управления.
 */
struct LoopSettings {
    StopCriterion criterion = StopCriterion::ByCount;
    int totalSteps = 45;
    double epsilon = 0.05;
    int holdWindow = 3;
    int safetyLimit = 1000;
    double targetLevel = 50.0;
};

/**
 * @struct TraceSample
 * @brief Запись состояния системы на одном такте симуляции.
 */
struct TraceSample {
    int tickIndex = 0;
    double elapsed = 0.0;
    double target = 0.0;
    double plantOutput = 0.0;
    double errorValue = 0.0;
    double controlSignal = 0.0;
    bool saturated = false;
};

/**
 * @struct LoopSummary
 * @brief Интегральные и динамические показатели качества регулирования.
 */
struct LoopSummary {
    bool settled = false;
    double overshootPct = 0.0;
    double residualError = 0.0;
    double integralAbsError = 0.0;
    double peakControl = 0.0;
    int clampCount = 0;
};

/**
 * @struct LoopTrace
 * @brief Результат полного прогона замкнутой САУ: ряд отсчётов и сводные метрики.
 */
struct LoopTrace {
    std::vector<TraceSample> samples;
    LoopSummary summary;
};

/**
 * @class LoopDivergenceError
 * @brief Исключение при численном расхождении объекта в замкнутом контуре.
 */
class LoopDivergenceError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @class ControlLoopEngine
 * @brief Статический исполнитель моделирования САУ с поддержкой постоянной и ступенчатой уставки.
 */
class ControlLoopEngine {
public:
    static constexpr double kStabilityCap = 1.0e9;

    /**
     * @brief Выполняет симуляцию при постоянном задающем воздействии.
     * @param plant Объект управления.
     * @param pid Дискретный ПИД-регулятор.
     * @param settings Параметры режима А или Б.
     * @return Траектория и показатели качества LoopTrace.
     */
    static LoopTrace execute(IPlant& plant, DiscretePid& pid, const LoopSettings& settings);

    /**
     * @brief Выполняет симуляцию по заданному вектору уставок по тактам.
     * @param plant Объект управления.
     * @param pid Дискретный ПИД-регулятор.
     * @param settings Базовые настройки (число шагов берётся из schedule при ByCount).
     * @param schedule Последовательность значений уставки w(tau).
     * @return Траектория и показатели качества LoopTrace.
     */
    static LoopTrace executeSchedule(
        IPlant& plant,
        DiscretePid& pid,
        const LoopSettings& settings,
        const std::vector<double>& schedule
    );

    /**
     * @brief Сохраняет траекторию в CSV-поток для последующей визуализации.
     * @param stream Выходной поток.
     * @param trace Результат моделирования.
     * @param plantSlug Короткий идентификатор модели.
     */
    static void exportCsvFile(std::ostream& stream, const LoopTrace& trace, std::string_view plantSlug);

    /**
     * @brief Печатает форматированную таблицу переходного процесса.
     * @param stream Поток вывода.
     * @param trace Результат моделирования.
     */
    static void renderConsoleReport(std::ostream& stream, const LoopTrace& trace);
};

} // namespace tmau::as06811
