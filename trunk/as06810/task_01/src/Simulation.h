#pragma once

#include "Excitation.h"
#include "ProcessModel.h"

#include <cstddef>
#include <string>
#include <vector>

namespace lab01 {

/** @brief Максимально допустимое число шагов в одном опыте. */
inline constexpr std::size_t kMaxSteps = 1000;

/** @brief Один отсчёт переходного процесса. */
struct Sample {
    std::size_t step; ///< Номер такта t.
    double input;     ///< Воздействие u(t).
    double output;    ///< Выход y(t+1).
};

/** @brief Полная траектория одного опыта. */
struct RunResult {
    std::string modelTag;    ///< Тег модели для CSV.
    std::string modelTitle;  ///< Название модели.
    std::string signalTag;   ///< Тег воздействия.
    std::string signalTitle; ///< Название воздействия.
    std::vector<Sample> samples; ///< Отсчёты в порядке времени.
};

/** @brief Сводные показатели траектории. */
struct Statistics {
    double minOutput = 0.0;  ///< Минимальное значение y.
    double maxOutput = 0.0;  ///< Максимальное значение y.
    double finalOutput = 0.0;///< Последнее значение y.
    std::size_t samples = 0; ///< Число отсчётов.
};

/**
 * @brief Выполнить один опыт: сбросить модель и подать воздействие.
 * @param model Объект управления.
 * @param modelTag Короткий тег модели.
 * @param modelTitle Название модели.
 * @param signal Вид входного воздействия.
 * @param steps Число шагов, от 1 до kMaxSteps.
 * @return Траектория и метаданные опыта.
 * @throws std::invalid_argument Если число шагов недопустимо.
 * @throws std::overflow_error Если выход модели перестал быть конечным.
 */
RunResult simulate(ProcessModel& model, const std::string& modelTag,
                   const std::string& modelTitle, SignalKind signal,
                   std::size_t steps);

/**
 * @brief Вычислить минимум, максимум и последнее значение выхода.
 * @throws std::invalid_argument Если траектория пуста.
 */
Statistics summarize(const RunResult& result);

} // namespace lab01
