/**
 * @file ClosedLoopSimulator.h
 * @brief Замкнутый симулятор САУ (Режим А: n шагов, Режим Б: допуск |e| <= eps).
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "Model.h"
#include "PidController.h"

/**
 * @enum SimulationMode
 * @brief Режимы проведения симуляции замкнутой САУ.
 */
enum class SimulationMode {
    /** @brief Режим А: моделирование фиксированного числа тактов n. */
    FixedSteps = 1,
    /** @brief Режим Б: моделирование до достижения |e_tau| <= epsilon. */
    Tolerance = 2
};

/**
 * @struct SimulationConfig
 * @brief Настройки запуска замкнутого контура управления.
 */
struct SimulationConfig {
    /** @brief Выбранный режим остановки симуляции (Режим А или Режим Б). */
    SimulationMode mode = SimulationMode::FixedSteps;
    /** @brief Число тактов моделирования для Режима А (должно быть > 0). */
    int steps = 40;
    /** @brief Допустимая ошибка регулирования epsilon для Режима Б (> 0). */
    double tolerance = 0.05;
    /** @brief Количество подряд идущих тактов в допуске для подтверждения установившегося режима. */
    int settleWindow = 3;
    /** @brief Ограничение максимального числа тактов в Режиме Б (защита от зацикливания). */
    int maxSteps = 2000;
    /** @brief Заданное значение (уставка температуры) по умолчанию w(t). */
    double setpoint = 50.0;
    /** @brief Начальное значение выхода объекта y(0) для вычисления ошибки на первом такте. */
    double initialOutput = 0.0;
};

/**
 * @struct ClosedLoopPoint
 * @brief Данные одного такта симуляции замкнутой САУ.
 */
struct ClosedLoopPoint {
    /** @brief Порядковый номер шага (начиная с 1). */
    int step = 0;
    /** @brief Момент дискретного времени t = (step - 1) * dt. */
    double time = 0.0;
    /** @brief Задающее воздействие (уставка) w(tau). */
    double setpoint = 0.0;
    /** @brief Регулируемая переменная на выходе объекта y(tau + 1). */
    double output = 0.0;
    /** @brief Текущая ошибка регулирования после такта e = w(tau) - y(tau + 1). */
    double error = 0.0;
    /** @brief Управляющий сигнал от ПИД-регулятора u(tau). */
    double control = 0.0;
    /** @brief Признак выхода актуатора на ограничение на данном шаге. */
    bool saturated = false;
};

/**
 * @struct ControlQualityMetrics
 * @brief Инженерные показатели качества переходного процесса.
 */
struct ControlQualityMetrics {
    /** @brief Флаг достижения установившегося режима (для Режима Б) или завершения цикла. */
    bool converged = false;
    /** @brief Перерегулирование в процентах относительно установившегося/заданного уровня. */
    double overshootPercent = 0.0;
    /** @brief Установившаяся ошибка e_ss на последнем такте. */
    double steadyStateError = 0.0;
    /** @brief Интеграл абсолютной ошибки (IAE). */
    double iae = 0.0;
    /** @brief Максимальное абсолютное значение управляющего воздействия |u|max. */
    double maxAbsControl = 0.0;
    /** @brief Число шагов в состоянии насыщения актуатора. */
    int saturatedSteps = 0;
};

/**
 * @struct SimulationResult
 * @brief Полный результат симуляции: временной ряд и метрики качества.
 */
struct SimulationResult {
    /** @brief Последовательность точек переходного процесса. */
    std::vector<ClosedLoopPoint> points;
    /** @brief Итоговые показатели качества регулирования. */
    ControlQualityMetrics metrics;
};

/**
 * @class SimulationError
 * @brief Исключение при переполнении или некорректной конфигурации симуляции.
 */
class SimulationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @class ClosedLoopSimulator
 * @brief Выполняет пошаговое моделирование объекта управления с ПИД-регулятором.
 */
class ClosedLoopSimulator {
public:
    /** @brief Максимально допустимое по модулю значение сигнала перед аварийной остановкой. */
    static constexpr double kDivergenceLimit = 1.0e9;

    /**
     * @brief Запускает симуляцию с постоянной уставкой из SimulationConfig.
     * @param model Объект управления (сбрасывается перед стартом).
     * @param controller ПИД-регулятор (сбрасывается перед стартом).
     * @param config Параметры режима А или Б.
     * @return Структура SimulationResult с таблицей отсчётов и метриками.
     */
    static SimulationResult run(
        Model& model,
        PidController& controller,
        const SimulationConfig& config
    );

    /**
     * @brief Запускает симуляцию с произвольным профилем уставки w(tau).
     * @tparam SetpointFn Тип вызываемого объекта (double(int)) для уставки w(tau).
     * @param model Объект управления.
     * @param controller ПИД-регулятор.
     * @param config Параметры симуляции.
     * @param setpointFn Функция вычисления уставки по индексу шага tau (0, 1, ...).
     * @return Структура SimulationResult с точками и метриками.
     */
    template <typename SetpointFn>
    static SimulationResult runWithProfile(
        Model& model,
        PidController& controller,
        const SimulationConfig& config,
        SetpointFn setpointFn
    ) {
        validateConfig(config);
        model.reset();
        controller.reset();

        const int limit = (config.mode == SimulationMode::FixedSteps)
            ? config.steps
            : config.maxSteps;
        const double dt = controller.gains().dt;

        SimulationResult result;
        result.points.reserve(static_cast<std::size_t>(std::min(limit, 4096)));

        double currentY = config.initialOutput;
        double lastSetpoint = config.setpoint;
        int settleStreak = 0;
        bool converged = (config.mode == SimulationMode::FixedSteps);

        for (int k = 0; k < limit; ++k) {
            const double w = setpointFn(k);
            lastSetpoint = w;
            const ClosedLoopPoint point = executeStep(model, controller, k, dt, w, currentY);
            result.points.push_back(point);
            currentY = point.output;

            if (updateSettleState(config, point.error, settleStreak)) {
                converged = true;
                break;
            }
        }

        result.metrics = computeMetrics(result.points, lastSetpoint, converged);
        return result;
    }

    /**
     * @brief Экспортирует результаты моделирования в CSV-поток.
     * @param out Выходной поток для записи CSV.
     * @param result Результат симуляции.
     * @param modelCsvName Безопасное имя модели.
     */
    static void writeCsv(
        std::ostream& out,
        const SimulationResult& result,
        std::string_view modelCsvName
    );

    /**
     * @brief Выводит результаты в строгом табличном виде в консоль.
     * @param out Поток вывода.
     * @param result Результат симуляции.
     */
    static void printTable(std::ostream& out, const SimulationResult& result);

private:
    static void validateConfig(const SimulationConfig& config);
    static ClosedLoopPoint executeStep(
        Model& model,
        PidController& controller,
        int stepIndex,
        double dt,
        double setpoint,
        double currentY
    );
    static bool updateSettleState(const SimulationConfig& config, double postError, int& settleStreak);
    static ControlQualityMetrics computeMetrics(
        const std::vector<ClosedLoopPoint>& points,
        double finalSetpoint,
        bool converged
    );
};
