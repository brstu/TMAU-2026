#pragma once
// Входные воздействия u_τ: ступенчатое, импульсное, гармоническое.
#include <string>
#include <vector>

enum class InputKind { Step, Impulse, Harmonic };

// Значение входа в момент tau: A (ступенька), 1 при tau = 0 и 0 далее (импульс), sin(tau).
double inputValue(InputKind kind, int tau, double amplitude);

// Название для вывода на экран и короткий латинский признак для имён файлов.
std::string inputLabel(InputKind kind);
std::string inputTag(InputKind kind);

// Значения u_0 ... u_steps; при отрицательном числе шагов бросает invalid_argument.
std::vector<double> buildInput(InputKind kind, int steps, double amplitude);
