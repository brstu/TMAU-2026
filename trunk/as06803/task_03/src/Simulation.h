#pragma once
/// @file Simulation.h
/// Интерфейс замкнутого контура управления.
#include "Model.h"
#include <vector>

/// Параметры позиционного регулятора.
struct Gains {
    double kp; ///< Пропорциональное усиление.
    double ki; ///< Интегральное усиление.
    double kd; ///< Дифференциальное усиление.
};

/// ПИД с ограничением интегральной составляющей и выхода.
class PID {
public:
    /// Создаёт регулятор с нулевой историей.
    PID(Gains gains, double dt, double limit);
    /// Обновляет состояние по ошибке и возвращает ограниченное управление.
    double update(double error);
private:
    Gains gains_;
    double dt_;
    double limit_;
    double integral_ = 0;
    double previous_ = 0;
    bool first_ = true;
};

/// Режимы завершения расчёта.
enum class Mode { Fixed, Tolerance };

/// Входные данные одного эксперимента.
struct Settings {
    Gains gains; ///< Настройка ПИД.
    double limit; ///< Модуль предельного управления.
    double target = 50; ///< Заданная температура, °C.
    double initial = 0; ///< Начальная температура, °C.
    double dt = 0.1; ///< Шаг, с.
    int steps = 200; ///< Число шагов или защитный предел.
    Mode mode = Mode::Fixed; ///< Критерий окончания.
    double epsilon = 0.1; ///< Допуск по абсолютной ошибке, °C.
};

/// Состояние до и после применения u[k].
struct Sample {
    double time; ///< Время начала шага.
    double y; ///< Температура до шага.
    double error; ///< Отклонение от задания до шага.
    double u; ///< Управление на интервале.
    double next; ///< Температура после шага.
};

/// Возвращает настройки для номера объекта от 1 до 3.
Settings defaults(int number);
/// Возвращает объект варианта 8 по номеру пункта меню.
const Model& plant(int number);
/// Рассчитывает траекторию. В режиме допуска возможен пустой результат.
std::vector<Sample> simulate(const Model& model, const Settings& settings);
