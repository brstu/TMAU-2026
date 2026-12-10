#ifndef TASK02_INPUT_TYPE_HPP
#define TASK02_INPUT_TYPE_HPP

// Вид входного воздействия. Базовый тип задан явно, чтобы перечисление
// имело предсказуемый размер и не совпадало с реализацией ЛР №1.
enum class InputType : unsigned char
{
    Step = 1,
    Impulse = 2,
    Harmonic = 3
};

#endif // TASK02_INPUT_TYPE_HPP
