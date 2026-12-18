/**
 * @file Model.h
 * @brief Абстрактный объект управления (plant) из лабораторной работы №1.
 */
#ifndef MODEL_BASE_H
#define MODEL_BASE_H

#include <string>

/**
 * @brief Базовый класс для всех объектов управления варианта 19.
 *
 * Хранит текущее значение выхода @f$y@f$ и задаёт общий интерфейс
 * пошагового расчёта. ПИД-регулятор работает с объектом только через
 * этот интерфейс, поэтому объекты можно переключать без изменения
 * кода регулятора и симулятора.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Один шаг моделирования.
     * @param input Управляющее воздействие @f$u_\tau@f$.
     * @return Новое значение выхода @f$y_{\tau+1}@f$.
     */
    virtual double calculateNext(double input) = 0;

    /// @brief Вернуть объект в нулевое начальное состояние.
    virtual void reset() = 0;

    /// @brief Человекочитаемое имя объекта (для вывода и отчётов).
    virtual std::string name() const = 0;

    /**
     * @brief Шаг квантования по времени @f$\Delta t@f$.
     * @return Для дискретных моделей 1.9 и 2.3 — 1.0 (один такт),
     *         для дифференциального уравнения 3.7 — шаг метода Эйлера.
     */
    virtual double timeStep() const { return 1.0; }

    /// @brief Текущее значение выхода.
    double getY() const { return y_curr; }

    /// @brief Принудительно установить выход (используется наследниками).
    void setY(double value) { y_curr = value; }

private:
    double y_curr = 0.0; ///< Выход по умолчанию — нулевое начальное состояние.
};

#endif // MODEL_BASE_H
