/**
 * @file Plant.h
 * @brief Выбор объекта управления (Plant) из моделей практической работы №1.
 *
 * Сами модели не копируются: классы Model1_7, Model2_9 и Model3_1
 * подключаются из каталога task_01/src.
 */
#ifndef PLANT_H
#define PLANT_H

#include <memory>
#include <string>

#include "Model.h"

/// Объект управления по варианту 7 из ПР №1
enum class PlantKind {
    Linear17 = 1,    ///< линейная модель 1.7 с историей управления
    Nonlinear29 = 2, ///< нелинейная модель 2.9 (корневая модуляция входа)
    Decay31 = 3,     ///< ДУ 3.1 \f$dy/dt = -ay\f$ как есть (вход не влияет на выход)
    Driven31 = 4     ///< ДУ 3.1 с каналом нагревателя \f$dy/dt = -ay + bu\f$
};

/**
 * @brief Коэффициенты моделей варианта 7.
 *
 * Значения по умолчанию совпадают с ПР №1, кроме начального значения
 * модели 3.1: для неуправляемого объекта взята начальная температура 30,
 * чтобы было видно, что выход не реагирует на регулятор.
 */
struct PlantParams {
    double a17 = 0.6;  ///< Model 1.7: коэффициент при \f$y_\tau\f$
    double b1 = 0.5;   ///< Model 1.7: коэффициент при \f$u_\tau\f$
    double b2 = 0.3;   ///< Model 1.7: коэффициент при \f$u_{\tau-1}\f$
    double b3 = 0.2;   ///< Model 1.7: коэффициент при \f$u_{\tau-2}\f$
    double a29 = 0.7;  ///< Model 2.9: коэффициент при \f$y_\tau\f$
    double b29 = 1.0;  ///< Model 2.9: коэффициент при \f$\sqrt{|u|}\,\mathrm{sign}\,u\f$
    double a31 = 1.0;  ///< Model 3.1: коэффициент затухания \f$a\f$
    double dt31 = 0.1; ///< Model 3.1: шаг Эйлера \f$\Delta t\f$
    double y0Decay = 30.0; ///< Model 3.1 без управления: начальная температура
    double b31 = 1.0;  ///< Model 3.1 с нагревателем: коэффициент \f$b\f$
    double y0Driven = 0.0; ///< Model 3.1 с нагревателем: начальная температура
};

/**
 * @brief Создаёт объект управления в начальном состоянии.
 * @param kind   тип модели
 * @param params коэффициенты моделей
 * @return указатель на модель из ПР №1
 */
std::unique_ptr<Model> makePlant(PlantKind kind, const PlantParams& params);

/**
 * @brief Имя модели, используется в таблицах и именах CSV-файлов.
 * @param kind тип модели
 * @return например, "Linear_1_7"
 */
std::string plantName(PlantKind kind);

/**
 * @brief Такт квантования регулятора для данной модели.
 *
 * Модели 1.7 и 2.9 заданы разностными уравнениями с единичным шагом,
 * поэтому \f$\Delta t = 1\f$. Для модели 3.1 такт совпадает с шагом Эйлера.
 *
 * @param kind   тип модели
 * @param params коэффициенты моделей
 * @return \f$\Delta t\f$
 */
double plantTimeStep(PlantKind kind, const PlantParams& params);

/**
 * @brief Преобразует номер пункта меню в тип модели.
 * @param menuItem 1, 2, 3 или 4
 * @param kind     результат
 * @return false, если номер вне диапазона
 */
bool plantFromMenu(int menuItem, PlantKind& kind);

/// Число объектов управления в меню
constexpr int kPlantCount = 4;

#endif // PLANT_H
