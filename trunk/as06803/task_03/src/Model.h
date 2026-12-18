/**
 * @file Model.h
 * @brief Интерфейс объекта управления и математические модели варианта 8.
 */

#ifndef MODEL_H
#define MODEL_H

#include <complex>
#include <string>

/** @brief Виды дискретных входных воздействий для вспомогательных исследований. */
enum class InputSignal {
    Step = 1,
    Impulse = 2,
    Harmonic = 3
};

/**
 * @brief Общий интерфейс объекта управления.
 * @details Состояния объекта передаются явно. Это позволяет одному циклу
 * моделирования работать с различными уравнениями без знания их конкретного типа.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Вычисляет выходную величину на следующем шаге.
     * @param yCurrent Выход объекта на текущем шаге.
     * @param yPrevious Выход объекта на предыдущем шаге.
     * @param uCurrent Текущее управляющее воздействие.
     * @param uPrevious Предыдущее управляющее воздействие.
     * @param deltaT Длительность шага интегрирования.
     * @return Новое значение выхода объекта.
     */
    virtual double nextStep(double yCurrent,
                            double yPrevious,
                            double uCurrent,
                            double uPrevious,
                            double deltaT) const = 0;

    /** @brief Возвращает название объекта для консоли и CSV. */
    virtual std::string name() const = 0;
    /**
     * @brief Возвращает признак устойчивости в соответствии с реализацией модели.
     * @note Базовая реализация не выполняет аналитическую проверку устойчивости;
     * её результат не является доказательством устойчивости замкнутой системы.
     */
    virtual bool isStable() const;
    /** @brief Формирует текст о наличии или результате анализа устойчивости. */
    virtual std::string stabilityInfo() const;
};

/**
 * @brief Линейная разностная модель 1.8.
 * @details y(k+1) = a1*y(k) + a2*y(k-1) + b1*u(k) + b2*u(k-1).
 * Первые два коэффициента описывают авторегрессионную часть, вторые два —
 * влияние текущего и предыдущего управляющего сигнала.
 */
class LinearModel18 : public Model {
private:
    double a1;
    double a2;
    double b1;
    double b2;

public:
    /**
     * @brief Инициализирует четыре коэффициента разностного уравнения.
     * @param a1 Вес текущего выхода.
     * @param a2 Вес предыдущего выхода.
     * @param b1 Вес текущего управления.
     * @param b2 Вес предыдущего управления.
     */
    LinearModel18(double a1, double a2, double b1, double b2);

    double nextStep(double yCurrent,
                    double yPrevious,
                    double uCurrent,
                    double uPrevious,
                    double deltaT) const override;

    std::string name() const override;
    bool isStable() const override;
    std::string stabilityInfo() const override;
};

/**
 * @brief Нелинейная модель 2.10.
 * @details Следующее состояние определяется гиперболическим тангенсом
 * текущего выхода и кубом текущего управляющего воздействия.
 */
class NonlinearModel210 : public Model {
private:
    double a;
    double b;

public:
    /**
     * @brief Устанавливает коэффициенты нелинейного объекта.
     * @param a Вес гиперболического тангенса.
     * @param b Вес кубической составляющей управляющего сигнала.
     */
    NonlinearModel210(double a, double b);

    double nextStep(double yCurrent,
                    double yPrevious,
                    double uCurrent,
                    double uPrevious,
                    double deltaT) const override;

    std::string name() const override;
};

/**
 * @brief Дифференциальная модель 3.2, dy/dt = b*u.
 * @details Численное решение выполняется явным методом Эйлера:
 * y(k+1) = y(k) + deltaT*b*u(k).
 */
class DifferentialModel32 : public Model {
private:
    double b;

public:
    /** @param b Коэффициент передачи входного сигнала в производную выхода. */
    explicit DifferentialModel32(double b);

    double nextStep(double yCurrent,
                    double yPrevious,
                    double uCurrent,
                    double uPrevious,
                    double deltaT) const override;

    std::string name() const override;
};

/**
 * @brief Возвращает значение выбранного входного воздействия.
 * @param signal Тип сигнала.
 * @param tau Номер дискретного отсчёта.
 * @param stepAmplitude Амплитуда ступенчатого сигнала.
 * @return Значение ступени, единичного импульса или гармонического сигнала.
 */
double getInputValue(InputSignal signal, int tau, double stepAmplitude);
/** @brief Возвращает русскоязычное название вида воздействия. */
std::string getInputSignalName(InputSignal signal);

#endif
