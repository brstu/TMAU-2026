/**
 * @file Simulation.h
 * @brief Моделирование замкнутой системы «ПИД-регулятор — объект».
 */
#ifndef SIMULATION_H
#define SIMULATION_H

#include <iosfwd>
#include <string>
#include <vector>

#include "Model.h"
#include "PidController.h"

/// @brief Режим проведения симуляции.
enum class SimMode {
    FixedSteps,   ///< Режим А: ровно @c steps шагов.
    UntilSettled  ///< Режим Б: пока @f$|e|@f$ не станет не больше @c epsilon.
};

/// @brief Настройки симуляции.
struct SimConfig {
    SimMode mode = SimMode::FixedSteps; ///< Режим работы.
    double setpoint = 40.0;  ///< Заданное значение (температура) @f$w@f$.
    int steps = 100;         ///< Режим А: число шагов @f$n@f$.
    double epsilon = 0.1;    ///< Режим Б: допустимая ошибка @f$\epsilon@f$.
    int holdSteps = 5;       ///< Режим Б: сколько шагов подряд ошибка должна быть в пределах (1 = первое попадание).
    int maxSteps = 10000;    ///< Режим Б: предохранитель от бесконечного цикла.
};

/// @brief Одна строка таблицы результатов.
struct SimRow {
    int step;   ///< Номер шага @f$k@f$.
    double t;   ///< Время @f$k\Delta t@f$.
    double w;   ///< Заданное значение.
    double y;   ///< Выход объекта в начале шага.
    double e;   ///< Ошибка @f$w - y@f$.
    double u;   ///< Управляющее воздействие, поданное на объект на этом шаге.
};

/// @brief Показатели качества переходного процесса.
struct SimMetrics {
    double overshootPercent = 0.0; ///< Перерегулирование, % от @f$|w|@f$.
    int settlingStep = -1;         ///< Шаг входа в 2%-коридор без выхода из него (-1 — не вошёл).
    double settlingTime = -1.0;    ///< То же во времени (-1 — не вошёл).
    double finalError = 0.0;       ///< @f$|e|@f$ на последнем шаге.
};

/// @brief Результат симуляции.
struct SimResult {
    std::vector<SimRow> rows;  ///< Таблица результатов.
    bool finished = false;     ///< Условие остановки выполнено (в режиме Б — достигнут @f$\epsilon@f$).
    SimMetrics metrics;        ///< Показатели качества.
};

/**
 * @brief Провести симуляцию замкнутой системы.
 *
 * На каждом шаге: @f$e_k = w - y_k@f$, @f$u_k@f$ = ПИД(@f$e_k@f$),
 * @f$y_{k+1}@f$ = объект(@f$u_k@f$). Объект и регулятор сбрасываются в начале.
 *
 * @param plant  Объект управления.
 * @param pid    Регулятор; его @c dt должен совпадать с @c plant.timeStep().
 * @param config Настройки и режим.
 * @throw std::invalid_argument при несовпадении шагов или некорректных настройках.
 */
SimResult runSimulation(Model& plant, PidController& pid, const SimConfig& config);

/// @brief Показатели качества по готовой таблице (2%-коридор вокруг @f$w@f$).
SimMetrics computeMetrics(const std::vector<SimRow>& rows, double dt);

/// @brief Вывести результаты таблицей: заголовок + строки, столбцы разделены табуляцией.
void printTable(std::ostream& out, const SimResult& result);

/// @brief Вывести краткую сводку по показателям качества.
void printSummary(std::ostream& out, const SimResult& result);

/// @brief Записать таблицу CSV в уже открытый поток.
void printCsv(std::ostream& out, const SimResult& result);

/**
 * @brief Сохранить таблицу в CSV: `step,t,w,y,e,u`.
 * @return @c false, если путь небезопасен или файл не удалось записать. Допускаются только относительные пути внутри рабочего каталога.
 */
bool writeCsv(const std::string& path, const SimResult& result);

#endif // SIMULATION_H
