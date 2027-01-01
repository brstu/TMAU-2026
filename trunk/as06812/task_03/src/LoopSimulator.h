/**
 * @file LoopSimulator.h
 * @brief Объявление структур данных и класса симуляции замкнутого контура управления.
 */

#pragma once

#include "PidRegulator.h"
#include "Plant.h"

#include <string>
#include <vector>

/**
 * @enum SimulationMode
 * @brief Режимы завершения симуляции замкнутой САУ.
 */
enum class SimulationMode
{
    FixedSteps, ///< Режим А: моделирование в течение фиксированного числа шагов n.
    UntilSettled ///< Режим Б: моделирование до выполнения условия |e| <= epsilon.
};

/**
 * @struct LoopConfig
 * @brief Конфигурация параметров запуска симуляции замкнутого контура.
 */
struct LoopConfig
{
    SimulationMode mode = SimulationMode::FixedSteps; ///< Выбранный режим симуляции (А или Б).
    int steps = 100; ///< Число шагов n для режима А.
    double epsilon = 0.01; ///< Допустимая абсолютная ошибка epsilon для режима Б.
    int settleHold = 5; ///< Число подряд идущих шагов удержания внутри зоны |e| <= epsilon.
    int maxSteps = 3000; ///< Предохранительный лимит шагов для режима Б.
};

/**
 * @struct StepRecord
 * @brief Запись состояния контура управления на одном дискретном шаге.
 */
struct StepRecord
{
    int step = 0; ///< Порядковый номер шага.
    double time = 0.0; ///< Момент модельного времени t = step * T0.
    double setpoint = 0.0; ///< Заданное значение w.
    double output = 0.0; ///< Регулируемая переменная y.
    double error = 0.0; ///< Ошибка регулирования e = w - y.
    double control = 0.0; ///< Сформированное управляющее воздействие u.
};

/**
 * @struct LoopResult
 * @brief Результат прогона цикла регулирования.
 */
struct LoopResult
{
    std::vector<StepRecord> records; ///< Журнал шагов прогона.
    bool settled = false; ///< Флаг достижения порога ошибки в режиме Б.
    int stepsDone = 0; ///< Фактическое число выполненных шагов.
};

/**
 * @class LoopSimulator
 * @brief Координатор замкнутого контура «ПИД-регулятор + объект управления».
 */
class LoopSimulator
{
public:
    /**
     * @brief Выполняет прогон цикла регулирования в соответствии с конфигурацией.
     * @param plant Объект управления.
     * @param regulator ПИД-регулятор.
     * @param setpoint Заданное значение регулируемой величины.
     * @param config Параметры режима А или Б.
     * @return Результат прогона с журналом шагов.
     */
    LoopResult run(IPlant& plant, PidRegulator& regulator, double setpoint, const LoopConfig& config) const;

    /**
     * @brief Выполняет прогон объекта без регулятора при постоянном воздействии.
     * @param plant Объект управления.
     * @param input Постоянное входное воздействие.
     * @param steps Число шагов прогона.
     * @param sampleTime Шаг квантования для шкалы времени.
     * @return Результат прогона с журналом шагов.
     */
    LoopResult runOpenLoop(IPlant& plant, double input, int steps, double sampleTime) const;

    /**
     * @brief Печатает журнал шагов в консоль в табличном виде.
     * @param result Результат прогона.
     */
    void printTable(const LoopResult& result) const;

    /**
     * @brief Сохраняет журнал шагов в CSV-файл с заголовком step,time,setpoint,output,error,control.
     * @param result Результат прогона.
     * @param filePath Путь к выходному файлу.
     * @return true при успешной записи файла.
     */
    bool exportCsv(const LoopResult& result, const std::string& filePath) const;
};