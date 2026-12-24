/** @file control.hpp
 *  @brief Замкнутый контур для моделей 1.10, 2.4 и 3.8 варианта 20.
 */
#pragma once
#include <iosfwd>
#include <vector>

namespace thermal {
/// Объект из первой лабораторной работы.
enum class Object { delayed = 1, logarithmic, decay };
/// Режим А выполняет все шаги, режим Б проверяет допуск до очередного шага.
enum class Mode { fixed, tolerance };
/// Причина завершения расчёта.
enum class Stop { completed, reached, limit };
/// Коэффициенты пропорционального, интегрального и дифференциального звеньев.
struct Gains {
    double kp; ///< Пропорциональный коэффициент.
    double ki; ///< Интегральный коэффициент.
    double kd; ///< Дифференциальный коэффициент.
};
/// Задача в градусах Цельсия. Начальная температура и температура среды равны 20 °C.
struct Experiment {
    Object object; ///< Математическая модель объекта.
    Mode mode; ///< Выбранный критерий остановки.
    Gains gains; ///< Коэффициенты ПИД-регулятора.
    double target; ///< Температурная уставка, °C.
    double epsilon; ///< Полуширина допуска, °C.
    int maxSteps; ///< Точное число шагов для А и верхний предел для Б.
};
/// Измерение после k переходов. input — команда, приведшая к этому состоянию.
struct Point {
    int k; ///< Номер отсчёта.
    double time; ///< Время от начала эксперимента, с.
    double temperature; ///< Измеренная температура, °C.
    double error; ///< Разность между уставкой и измерением, °C.
    double input; ///< Команда за предыдущий интервал.
};
/// Траектория включает состояние при k=0.
struct Result {
    std::vector<Point> samples; ///< Отсчёты и начальное состояние.
    Stop stop; ///< Критерий окончания эксперимента.
};
/// Параметры, выбранные последовательным подбором для заданного объекта.
Gains preset(Object object);
/// Интервал отсчётов, с. Для 3.8 это также шаг Эйлера.
double interval(Object object);
/// Инкрементный регулятор с ограничением команды нагревателя [0,12].
class Controller {
public:
    /// Начальные ошибки и команда равны нулю. Шаг должен быть положительным.
    Controller(Gains gains, double dt);
    /// Рассчитать и запомнить ограниченную команду для текущей ошибки.
    double update(double error);
private:
    Gains gains_;
    double dt_;
    double previous_{};
    double older_{};
    double input_{};
};
/// Динамика объекта в отклонениях от 20 °C с нулевой предысторией управления.
class Plant {
public:
    /// Создать объект с заданным начальным отклонением.
    explicit Plant(Object object, double deviation = 0);
    /// Применить команду и вернуть следующее отклонение температуры.
    double advance(double input);
private:
    Object object_;
    double y_;
    double last_{};
    double delayed_{};
};
/// Провести один независимый эксперимент. Ошибочные параметры отклоняются.
Result run(const Experiment& settings);
/// Записать таблицу с заголовком k,time,target,temperature,error,input.
void writeCsv(std::ostream& out, const Experiment& settings, const Result& result);
}
