#ifndef TASK03_MODEL_H
#define TASK03_MODEL_H

/**
 * @file Model.h
 * @brief Базовый интерфейс объекта управления из практической работы №1.
 */

/**
 * @class Model
 * @brief Абстрактная дискретная модель объекта управления.
 *
 * Класс хранит текущее состояние @f$y@f$ и шаг квантования @f$\Delta t@f$.
 * Наследники реализуют один такт `step(u)`, соответствующий уравнению
 * варианта 4 из практической работы №1.
 */
class Model {
private:
    double y;      ///< текущее состояние объекта @f$y_k@f$.
    double dt;     ///< шаг квантования @f$\Delta t@f$.

protected:
    /**
     * @brief Шаг квантования, доступный наследникам.
     * @return @f$\Delta t@f$.
     */
    double getDt() const { return dt; }

public:
    /**
     * @brief Создаёт модель с заданным начальным состоянием.
     * @param start_y начальное состояние @f$y_0@f$.
     * @param step_size шаг квантования @f$\Delta t > 0@f$.
     */
    Model(double start_y, double step_size) : y(start_y), dt(step_size) {}

    virtual ~Model() = default;

    /**
     * @brief Выполняет один такт модели.
     * @param u входное воздействие @f$u_k@f$.
     */
    virtual void step(double u) = 0;

    /**
     * @brief Текущее состояние объекта.
     * @return @f$y_k@f$.
     */
    double getY() const { return y; }

    /**
     * @brief Принудительно задаёт состояние (используется в тестах).
     * @param value новое значение @f$y_k@f$.
     */
    void setY(double value) { y = value; }

    /**
     * @brief Человекочитаемое имя модели для отчёта и таблицы.
     * @return строка вида «Model 1.4 ...».
     */
    virtual const char* getName() const = 0;
};

#endif // TASK03_MODEL_H
