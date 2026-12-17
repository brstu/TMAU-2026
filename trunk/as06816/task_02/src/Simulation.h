#pragma once
#include "Model.h"
#include "InputProvider.h"
#include <functional>
#include <fstream>
#include <iostream>
#include <cmath>
// Моделирование и запись результатов в CSV
inline bool simulate(Model& model, InputProvider& signal, int n, const std::string& fileName) {
    std::ofstream csv(fileName);
    if (!csv.is_open()) {
        std::cout << "Не удалось создать файл " << fileName << "\n";
        return false;
    }

    model.reset();
    csv << "tau,u,y\n";

    for (int tau = 0; tau <= n; tau++) {
        double u = signal.valueAt(tau);
        double y = model.output();
        csv << tau << "," << u << "," << y << "\n";

        if (!std::isfinite(y) || std::fabs(y) > 1e6) {
            std::cout << "Выход расходится, расчёт остановлен на шаге " << tau << "\n";
            break;
        }
        if (tau < n) {
            model.step(u);
        }
    }
    return true;
}


inline bool simulate(Model& model, const std::function<double(int)>& signal, int n, const std::string& fileName) {
    FunctionInputProvider provider(signal);
    return simulate(model, provider, n, fileName);
}
