#pragma once
// Симуляция модели под действием входного сигнала, проверка устойчивости, вывод результатов.
#include <ostream>
#include <string>
#include <vector>

#include "InputSignal.h"
#include "Model.h"

struct Sample {
    int tau;
    double input;
    double output;
};

// Считает y_0 = y0, y_{τ+1} = model.nextStep(y_τ, u_τ) для τ = 0 ... steps-1 и возвращает
// отсчёты τ = 0 ... steps. Если значение перестало быть конечным (процесс расходится),
// расчёт останавливается и в результате отсчётов меньше, чем steps + 1.
std::vector<Sample> simulate(const Model& model, InputKind kind, int steps, double y0, double amplitude);

// Печатает результат проверки устойчивости; для неустойчивой модели — ещё и предупреждение.
// Вызывается до начала симуляции. Возвращает true, если модель устойчива.
bool reportStability(const Model& model, std::ostream& out);

// Таблица tau | u | y.
void printTable(const std::vector<Sample>& samples, std::ostream& out);

// Сохраняет отсчёты в csv-файл (столбцы tau,u,y); false, если файл не удалось записать.
bool saveCsv(const std::vector<Sample>& samples, const std::string& path);
