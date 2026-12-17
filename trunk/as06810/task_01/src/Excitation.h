#pragma once

#include <array>
#include <cstddef>

namespace lab01 {

/**
 * @brief Виды входных воздействий, подаваемых на модели.
 */
enum class SignalKind : unsigned char {
    Step,      ///< u(t) = 1.
    Impulse,   ///< u(0) = 1, u(t>0) = 0.
    Harmonic   ///< u(t) = sin(t).
};

/** @brief Все поддерживаемые воздействия в порядке меню. */
inline constexpr std::array<SignalKind, 3> kAllSignals{
    SignalKind::Step, SignalKind::Impulse, SignalKind::Harmonic};

/**
 * @brief Вычислить значение воздействия на такте step.
 * @param kind Вид воздействия.
 * @param step Номер такта, начиная с нуля.
 * @return Значение u(step).
 */
double signalValue(SignalKind kind, std::size_t step);

/** @brief Короткий машинный тег воздействия для имени CSV. */
const char* signalTag(SignalKind kind);

/** @brief Человекочитаемое название воздействия. */
const char* signalTitle(SignalKind kind);

} // namespace lab01
