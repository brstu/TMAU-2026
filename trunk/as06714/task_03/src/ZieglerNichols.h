/**
 * @file ZieglerNichols.h
 * @brief Настройка ПИД-регулятора методом Зиглера–Никольса (метод незатухающих колебаний).
 */
#ifndef ZIEGLER_NICHOLS_H
#define ZIEGLER_NICHOLS_H

#include <functional>
#include <memory>

#include "Model.h"
#include "PIDController.h"

/// Фабрика, создающая новый экземпляр объекта управления
using PlantFactory = std::function<std::unique_ptr<Model>()>;

/// Критические параметры контура с П-регулятором
struct UltimateParams {
    bool found = false; ///< граница колебательности найдена
    double ku = 0.0;    ///< критический коэффициент усиления \f$K_u\f$
    double tu = 0.0;    ///< период незатухающих колебаний \f$T_u\f$
};

/// Тип регулятора для таблицы Зиглера–Никольса
enum class ZnType { P, PI, PID };

/**
 * @brief Проверяет, затухают ли колебания в контуре с П-регулятором.
 *
 * Сравнивается размах выхода в двух последних четвертях окна моделирования.
 * Колебания считаются незатухающими, если размах в последней четверти
 * не меньше 90 % размаха в предыдущей или процесс разошёлся.
 *
 * @param factory  фабрика объекта
 * @param kp       коэффициент П-регулятора
 * @param setpoint задание
 * @param dt       такт квантования
 * @param steps    длина окна моделирования
 * @return true — незатухающие или расходящиеся колебания
 */
bool isSustained(const PlantFactory& factory, double kp, double setpoint, double dt,
                 int steps = 2000);

/**
 * @brief Находит \f$K_u\f$ и \f$T_u\f$ (метод незатухающих колебаний).
 *
 * Коэффициент П-регулятора удваивается до появления незатухающих
 * колебаний, затем граница уточняется делением отрезка пополам.
 * Ограничения актуатора на время поиска отключаются.
 *
 * @param factory  фабрика объекта
 * @param setpoint задание
 * @param dt       такт квантования
 * @param kpMax    верхняя граница поиска
 * @param steps    длина окна моделирования
 * @return критические параметры; found = false, если до kpMax колебаний нет
 */
UltimateParams findUltimateGain(const PlantFactory& factory, double setpoint, double dt,
                                double kpMax = 1e4, int steps = 2000);

/**
 * @brief Классические правила Зиглера–Никольса.
 *
 * | Тип | \f$K_p\f$ | \f$K_i\f$ | \f$K_d\f$ |
 * |-----|-----------|-----------|-----------|
 * | P   | \f$0.5K_u\f$  | 0 | 0 |
 * | PI  | \f$0.45K_u\f$ | \f$0.54K_u/T_u\f$ | 0 |
 * | PID | \f$0.6K_u\f$  | \f$1.2K_u/T_u\f$  | \f$0.075K_uT_u\f$ |
 *
 * @param ultimate критические параметры
 * @param type     тип регулятора
 * @return коэффициенты регулятора
 */
PidGains zieglerNicholsGains(const UltimateParams& ultimate, ZnType type);

#endif // ZIEGLER_NICHOLS_H
