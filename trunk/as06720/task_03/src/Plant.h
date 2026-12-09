/**
 * @file Plant.h
 * @brief Выбор объекта управления (Plant) из моделей практической работы №1.
 *
 * Сами модели не копируются: классы Model1_5, Model2_9 и Model3_3
 * подключаются из каталога task_01/src.
 */
#ifndef PLANT_H
#define PLANT_H

#include <memory>
#include <string>

#include "Model.h"

/// Объект управления по варианту 15 из ПР №1
enum class PlantKind {
    Linear15 = 1,    ///< линейная модель 1.5 с запаздыванием по состоянию
    Nonlinear29 = 2, ///< нелинейная модель 2.9 (корневая модуляция входа)
    Diff33 = 3       ///< ДУ первого порядка 3.3 (метод Эйлера)
};

/**
 * @brief Коэффициенты всех трёх моделей варианта 15.
 *
 * Значения по умолчанию совпадают с ПР №1.
 */
struct PlantParams {
    double a1 = 0.5;  ///< Model 1.5: коэффициент при \f$y_\tau\f$
    double a2 = 0.3;  ///< Model 1.5: коэффициент при \f$y_{\tau-k}\f$
    double b15 = 1.0; ///< Model 1.5: коэффициент при \f$u_\tau\f$
    int k = 2;        ///< Model 1.5: запаздывание, шагов
    double a29 = 0.7; ///< Model 2.9: коэффициент при \f$y_\tau\f$
    double b29 = 1.0; ///< Model 2.9: коэффициент при \f$\sqrt{|u|}\,\mathrm{sign}\,u\f$
    double a33 = 1.0; ///< Model 3.3: \f$dy/dt = -a y + b u\f$
    double b33 = 1.0; ///< Model 3.3: коэффициент при \f$u\f$
    double dt33 = 0.1;///< Model 3.3: шаг интегрирования \f$\Delta t\f$
};

/**
 * @brief Создаёт объект управления в нулевом начальном состоянии.
 * @param kind   тип модели
 * @param params коэффициенты моделей
 * @return указатель на модель из ПР №1
 */
std::unique_ptr<Model> makePlant(PlantKind kind, const PlantParams& params);

/**
 * @brief Имя модели, используется в таблицах и именах CSV-файлов.
 * @param kind тип модели
 * @return например, "Linear_1_5"
 */
std::string plantName(PlantKind kind);

/**
 * @brief Такт квантования регулятора для данной модели.
 *
 * Модели 1.5 и 2.9 заданы разностными уравнениями с единичным шагом,
 * поэтому \f$\Delta t = 1\f$. Для модели 3.3 такт совпадает с шагом Эйлера.
 *
 * @param kind   тип модели
 * @param params коэффициенты моделей
 * @return \f$\Delta t\f$
 */
double plantTimeStep(PlantKind kind, const PlantParams& params);

/**
 * @brief Преобразует номер пункта меню в тип модели.
 * @param menuItem 1, 2 или 3
 * @param kind     результат
 * @return false, если номер вне диапазона
 */
bool plantFromMenu(int menuItem, PlantKind& kind);

#endif // PLANT_H
