#ifndef TASK03_SIMULATION_H
#define TASK03_SIMULATION_H

#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "Model.h"
#include "PID.h"

/**
 * @file Simulation.h
 * @brief Замкнутый контур «ПИД-регулятор + объект управления» и вывод данных.
 */

/**
 * @brief Объекты управления варианта 4 из практической работы №1.
 */
enum class PlantType {
    Linear14 = 1,    ///< Model 1.4: @f$y_{k+1}=a y_k+b(u_k-u_{k-1})@f$.
    NonLinear26 = 2, ///< Model 2.6: @f$y_{k+1}=a_1 y_k^3-a_2 y_{k-1}+b u_k^2@f$.
    DiffEq38 = 3     ///< Model 3.8: @f$\dot y=-a_1 y-a_2 y^2+b u@f$ (Эйлер).
};

/**
 * @brief Параметры объекта управления.
 *
 * Поля @c a, @c a1, @c a2 и @c b используются разными моделями; для
 * конкретной модели важны только соответствующие коэффициенты.
 */
struct PlantParams {
    double a = 0.98;   ///< коэффициент @f$a@f$ (модель 1.4).
    double a1 = 0.02;  ///< коэффициент @f$a_1@f$ (модели 2.6 и 3.8).
    double a2 = 0.1;   ///< коэффициент @f$a_2@f$ (модели 2.6 и 3.8).
    double b = 0.1;    ///< коэффициент @f$b@f$ (все модели).
};

/**
 * @brief Параметры по умолчанию для выбранной модели.
 * @param type тип объекта.
 * @return согласованный набор коэффициентов.
 */
PlantParams defaultParams(PlantType type);

/**
 * @brief Создаёт объект управления по типу.
 * @param type тип модели.
 * @param params параметры модели.
 * @param y0 начальное состояние.
 * @param dt шаг квантования.
 * @return новая модель из практической работы №1.
 * @throw std::invalid_argument для неизвестного типа.
 */
std::unique_ptr<Model> makePlant(PlantType type, const PlantParams& params,
                                 double y0, double dt);

/**
 * @brief Одна строка таблицы переходного процесса.
 */
struct Record {
    int k;        ///< номер такта.
    double t;     ///< время @f$t=k\Delta t@f$.
    double w;     ///< уставка (задающее воздействие).
    double e;     ///< ошибка @f$e_k=w-y_k@f$.
    double u;     ///< управляющее воздействие.
    double y;     ///< выход объекта с регулятором.
    double yOpen; ///< выход объекта без регулятора при @f$u=w@f$.
};

/**
 * @brief Результат симуляции.
 */
struct SimResult {
    std::vector<Record> rows; ///< строки переходного процесса.
    bool steady = false;      ///< достигнут ли установившийся режим (режим Б).
};

/**
 * @class Simulation
 * @brief Моделирование замкнутой САУ с обратной связью.
 */
class Simulation {
private:
    PlantType type;
    PlantParams params;
    PID& pid;
    double w;
    double y0;
    double dt;

    Record makeRecord(int k, double y, double yOpen, double u) const;

public:
    /**
     * @param type_ тип объекта управления.
     * @param params_ параметры объекта.
     * @param pid_ регулятор (используется по ссылке).
     * @param w_ уставка.
     * @param y0_ начальное состояние объекта.
     * @param dt_ шаг квантования, @f$\Delta t > 0@f$.
     */
    Simulation(PlantType type_, const PlantParams& params_, PID& pid_,
               double w_, double y0_, double dt_);

    /**
     * @brief Режим А: фиксированное число тактов.
     * @param n число тактов @f$n \ge 0@f$.
     * @return @f$n+1@f$ строка, включая начальное состояние.
     */
    SimResult runFixedSteps(int n);

    /**
     * @brief Режим Б: моделирование до установления ошибки.
     *
     * Остановка происходит, когда @f$|e_k|<\varepsilon@f$ удерживается
     * @p hold тактов подряд. Параметр @p maxSteps защищает от зацикливания.
     *
     * @param eps требуемая точность @f$\varepsilon>0@f$.
     * @param maxSteps максимальное число тактов.
     * @param hold число подряд идущих тактов внутри коридора.
     * @return результат и признак достижения установившегося режима.
     */
    SimResult runUntilSteady(double eps, int maxSteps, int hold = 5);
};

/**
 * @brief Печатает таблицу переходного процесса.
 * @param rows строки результата.
 * @param out поток вывода.
 */
void printTable(const std::vector<Record>& rows, std::ostream& out);

/**
 * @brief Сохраняет результат в CSV.
 * @param rows строки результата.
 * @param path путь к файлу.
 * @return true при успешной записи.
 */
bool saveCsv(const std::vector<Record>& rows, const std::string& path);

#endif // TASK03_SIMULATION_H
