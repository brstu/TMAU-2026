/**
 * @file feedback_loop.hpp
 * @brief Объявление структур данных и класса симуляции замкнутой САУ (Вариант 16).
 */

#pragma once

#include "discrete_pid.hpp"
#include "dynamic_plants.hpp"

#include <string>
#include <vector>

namespace var16_sau {

/**
 * @enum TerminationRule
 * @brief Режим завершения симуляции замкнутой системы управления.
 */
enum class TerminationRule {
    FixedIterations = 1, ///< Режим А: расчёт строго в течение заданного количества шагов n.
    ErrorTolerance = 2   ///< Режим Б: остановка при входе и удержании ошибки в зоне |e(tau)| <= epsilon.
};

/**
 * @struct CycleTelemetry
 * @brief Телеметрия состояния замкнутой САУ на одном такте моделирования tau.
 */
struct CycleTelemetry {
    int stepIndex{0};     ///< Дискретный номер такта tau.
    double timePoint{0.0}; ///< Момент времени t = tau * delta_t.
    double setpoint{0.0};  ///< Заданное значение (уставка) w(tau).
    double output{0.0};    ///< Выход объекта управления y(tau).
    double error{0.0};     ///< Ошибка регулирования e(tau) = w(tau) - y(tau).
    double control{0.0};   ///< Управляющее воздействие u(tau).
};

/**
 * @struct EngineOptions
 * @brief Параметры запуска симуляции замкнутой системы.
 */
struct EngineOptions {
    TerminationRule rule{TerminationRule::FixedIterations}; ///< Выбранный режим завершения (А или Б).
    double setpoint{50.0};                                  ///< Целевое значение уставки w.
    double initialOutput{20.0};                             ///< Начальное состояние объекта y0.
    double timeStep{0.5};                                   ///< Шаг дискретизации delta_t (> 0).
    int maxIterations{100};                                 ///< Число шагов n (Режим А) или защитный лимит (Режим Б).
    double epsilon{0.05};                                   ///< Допустимая абсолютная ошибка установившегося режима.
    int confirmTicks{3};                                    ///< Число подряд идущих тактов удержания в допуске.
};

/**
 * @class FeedbackLoopEngine
 * @brief Исполнительный движок моделирования замкнутой САУ «ПИД-регулятор + Объект управления».
 */
class FeedbackLoopEngine {
public:
    /**
     * @brief Создаёт координатор замкнутого контура управления.
     * @param plant Ссылка на объект управления.
     * @param pid Ссылка на дискретный ПИД-регулятор.
     */
    FeedbackLoopEngine(DynamicPlantBase& plant, DiscretePidController& pid) noexcept;

    /**
     * @brief Выполняет цикл моделирования в соответствии с настройками режима А или Б.
     * @param options Конфигурация параметров запуска.
     * @return Вектор точек переходного процесса по всем тактам.
     * @throws ModelDomainException При некорректных параметрах конфигурации.
     */
    std::vector<CycleTelemetry> runLoop(const EngineOptions& options);

    /**
     * @brief Экспортирует массив телеметрии в CSV-файл (tau,t,w,y,e,u).
     * @param path Путь к создаваемому файлу.
     * @param data Вектор записей переходного процесса.
     * @throws ModelDomainException При ошибке открытия или записи файла.
     */
    static void saveCsv(const std::string& path, const std::vector<CycleTelemetry>& data);

private:
    DynamicPlantBase& plant_;
    DiscretePidController& pid_;
};

} // namespace var16_sau
