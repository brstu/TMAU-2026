#ifndef MODEL_H
#define MODEL_H

/**
 * @brief Базовый абстрактный класс математической модели.
 *
 * Определяет общий интерфейс для моделей системы управления.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Выполняет один шаг моделирования.
     * @param u Управляющее воздействие.
     * @param dt Шаг моделирования по времени.
     * @return Выходное значение модели.
     */
    virtual double step(double u, double dt) = 0;

    /**
     * @brief Сбрасывает состояние модели.
     * @param initial Начальное значение выхода модели.
     */
    virtual void reset(double initial) = 0;

    /**
     * @brief Возвращает текущее выходное значение модели.
     * @return Текущее значение выхода.
     */
    virtual double getOutput() const = 0;
};

/**
 * @brief Линейная математическая модель 1.10.
 *
 * Разностное уравнение:
 * y(t+1) = a1*y(t) + b1*u(t) + b2*u(t-2).
 *
 * Модель учитывает задержку управляющего воздействия на два шага.
 */
class Model110 : public Model {
private:
    double a1; ///< Коэффициент модели.
    double b1; ///< Коэффициент модели.
    double b2; ///< Коэффициент модели.

    double y = 0.0;  ///< Текущее выходное значение.
    double u1 = 0.0; ///< Предыдущее управляющее воздействие.
    double u2 = 0.0; ///< Управляющее воздействие с задержкой.

public:
    /**
     * @brief Создаёт линейную модель 1.10.
     */
    Model110(double a1, double b1, double b2);

    double step(double u, double dt) override;
    void reset(double initial) override;
    double getOutput() const override;
};

/**
 * @brief Нелинейная математическая модель 2.2.
 *
 * Разностное уравнение:
 * y(t+1) = a*y(t) + b*sat(u(t)).
 *
 * Управляющее воздействие ограничивается заданными пределами.
 */
class Model22 : public Model {
private:
    double a; ///< Коэффициент модели.
    double b; ///< Коэффициент модели.

    double uMin; ///< Минимальное управление.
    double uMax; ///< Максимальное управление.

    double y = 0.0; ///< Текущее выходное значение.

public:
    /**
     * @brief Создаёт нелинейную модель 2.2.
     */
    Model22(double a, double b,
            double uMin = -1.0,
            double uMax = 1.0);

    double step(double u, double dt) override;
    void reset(double initial) override;
    double getOutput() const override;
};

/**
 * @brief Дифференциальная математическая модель 3.4.
 *
 * Дифференциальное уравнение:
 * dy/dt = -a*y^2.
 *
 * Численное решение выполняется методом Эйлера.
 */
class Model34 : public Model {
private:
    double a; ///< Коэффициент дифференциального уравнения.
    double y = 1.0; ///< Текущее выходное значение.

public:
    /**
     * @brief Создаёт дифференциальную модель 3.4.
     */
    explicit Model34(double a);

    double step(double u, double dt) override;
    void reset(double initial) override;
    double getOutput() const override;
};

#endif