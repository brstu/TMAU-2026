/**
 * @file DrivenModel3_1.h
 * @brief Model 3.1 из ПР №1 с добавленным каналом управления.
 *
 * Практическая работа №3, вариант 7, группа АС-67, Никитин В. Н.
 */
#ifndef DRIVEN_MODEL_3_1_H
#define DRIVEN_MODEL_3_1_H

#include "Model3_1.h"

/**
 * @brief Model 3.1 (чистое затухание) с нагревателем на входе.
 *
 * Уравнение 3.1 \f$\dfrac{dy}{dt} = -a y\f$ не содержит входа, поэтому
 * регулятор на него не влияет (объект неуправляем). Для синтеза регулятора
 * к нему добавлен канал управления мощностью нагревателя:
 * \f[
 *   \frac{dy}{dt} = -a y + b u \;\Rightarrow\;
 *   y_{\tau+1} = \underbrace{y_\tau - \Delta t\,a\,y_\tau}_{\text{Model3\_1}} + \Delta t\,b\,u_\tau .
 * \f]
 *
 * Свободное движение рассчитывает унаследованный без изменений
 * Model3_1::calculateNext() из ПР №1, класс лишь добавляет слагаемое
 * \f$\Delta t\,b\,u_\tau\f$ (принцип суперпозиции для линейной системы).
 */
class DrivenModel3_1 : public Model3_1 {
public:
    /**
     * @param coeffA   коэффициент затухания \f$a\f$
     * @param coeffB   коэффициент передачи нагревателя \f$b\f$
     * @param timeStep шаг метода Эйлера \f$\Delta t\f$
     * @param initialY начальная температура \f$y_0\f$
     */
    DrivenModel3_1(double coeffA, double coeffB, double timeStep, double initialY);

    /**
     * @brief Шаг Эйлера с управлением.
     * @param input управление \f$u_\tau\f$
     * @return \f$y_{\tau+1} = (1 - a\Delta t) y_\tau + b\Delta t\,u_\tau\f$
     */
    double calculateNext(double input) override;

private:
    double b_;  ///< коэффициент передачи нагревателя
    double dt_; ///< шаг \f$\Delta t\f$ (копия, в Model3_1 он закрыт)
};

#endif // DRIVEN_MODEL_3_1_H
