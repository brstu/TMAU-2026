#pragma once

#include <memory>
#include <ostream>
#include <string>

#include "Model.h"
#include "DiscreteIntegrator.h"
#include "LogisticModel.h"
#include "InputDriveModel.h"
#include "StabilityAnalyzer.h"

// Создание модели по выбранному номеру и введённым параметрам.
// Вынесено из main(), чтобы логику выбора можно было проверять отдельно.
inline std::unique_ptr<Model> createModel(int modelNumber,
                                          double a, double b,
                                          double c, double dt,
                                          std::ostream& messages) {
    switch (modelNumber) {
    case 1:
        StabilityAnalyzer::checkAndWarn(a, messages);
        return std::make_unique<DiscreteIntegrator>(a, b);
    case 2:
        return std::make_unique<LogisticModel>(a, b, c);
    case 3:
        return std::make_unique<InputDriveModel>(b, dt);
    default:
        messages << "Неизвестный номер модели: " << modelNumber << '\n';
        return nullptr;
    }
}

inline std::string makeResultsFileName(int modelNumber, int signalType) {
    return "model_" + std::to_string(modelNumber) +
           "_signal_" + std::to_string(signalType) + ".csv";
}
