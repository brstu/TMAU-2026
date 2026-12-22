#pragma once

/**
 * @file Simulation.h
 * @brief Замкнутый контур "ПИД-регулятор + объект управления" и вывод результатов.
 */

#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "Model.h"
#include "PID.h"

/**
 * @brief Объекты управления из ЛР №1 (вариант 1).
 */
enum class PlantType
{
    Linear_1_1 = 1,   ///< Model 1.1: y(k+1) = a*y(k) + b*u(k)
    Deadzone_2_3 = 2, ///< Model 2.3: y(k+1) = a*y(k) + b*deadzone(u(k))
    Diff_3_5 = 3      ///< Model 3.5: y(k+1) = y(k) + dt*b*sin(u(k))
};

/**
 * @brief Параметры объекта управления.
 */
struct PlantParams
{
    double a = 0.8;     ///< коэффициент a (модели 1.1 и 2.3)
    double b = 0.2;     ///< коэффициент b
    double delta = 0.3; ///< ширина зоны нечувствительности (модель 2.3)
};

/**
 * @brief Создаёт объект управления по типу.
 * @param type   тип модели.
 * @param params параметры модели.
 * @return модель из ЛР №1.
 * @throw std::invalid_argument для неизвестного типа.
 */
std::unique_ptr<Model> makePlant(PlantType type, const PlantParams& params);

/**
 * @brief Одна строка таблицы переходного процесса.
 */
struct Record
{
    int k;        ///< номер такта
    double t;     ///< время t = k*T0
    double w;     ///< задающее воздействие (уставка)
    double e;     ///< ошибка e(k) = w - y(k)
    double u;     ///< управляющее воздействие u(k)
    double y;     ///< выход объекта с регулятором y(k)
    double yOpen; ///< выход объекта без регулятора (u = w), разомкнутая система
};

/**
 * @brief Результат симуляции.
 */
struct SimResult
{
    std::vector<Record> rows;
    bool steady = false;
};

/**
 * @class Simulation
 * @brief Моделирование САУ с обратной связью.
 */
class Simulation
{
private:
    const Model& plant;
    PID& pid;
    double w;
    double y0;
    double dt;

    Record makeRecord(int k, double y, double yOpen, double u) const;

public:
    Simulation(const Model& plant, PID& pid, double w, double y0, double dt);

    SimResult runFixedSteps(int n);
    SimResult runUntilSteady(double eps, int maxSteps, int hold = 5);
};

void printTable(const std::vector<Record>& rows, std::ostream& out);
bool saveCsv(const std::vector<Record>& rows, const std::string& path);