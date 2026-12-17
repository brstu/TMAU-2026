/**
 * @file Plant.cpp
 * @brief Создание объектов управления из ПР №1.
 */
#include "Plant.h"

#include "Model1_5.h"
#include "Model2_9.h"
#include "Model3_3.h"

std::unique_ptr<Model> makePlant(PlantKind kind, const PlantParams& params) {
    switch (kind) {
    case PlantKind::Linear15:
        return std::make_unique<Model1_5>(params.a1, params.a2, params.b15, params.k);
    case PlantKind::Nonlinear29:
        return std::make_unique<Model2_9>(params.a29, params.b29);
    default:
        return std::make_unique<Model3_3>(params.a33, params.b33, params.dt33);
    }
}

std::string plantName(PlantKind kind) {
    switch (kind) {
    case PlantKind::Linear15:    return "Linear_1_5";
    case PlantKind::Nonlinear29: return "Nonlinear_2_9";
    default:                     return "DiffEquation_3_3";
    }
}

double plantTimeStep(PlantKind kind, const PlantParams& params) {
    return (kind == PlantKind::Diff33) ? params.dt33 : 1.0;
}

bool plantFromMenu(int menuItem, PlantKind& kind) {
    if (menuItem < 1 || menuItem > 3) {
        return false;
    }
    kind = static_cast<PlantKind>(menuItem);
    return true;
}
