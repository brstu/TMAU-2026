/**
 * @file Plant.cpp
 * @brief Создание объектов управления из ПР №1.
 */
#include "Plant.h"

#include "DrivenModel3_1.h"
#include "Model1_7.h"
#include "Model2_9.h"
#include "Model3_1.h"

std::unique_ptr<Model> makePlant(PlantKind kind, const PlantParams& params) {
    switch (kind) {
    case PlantKind::Linear17:
        return std::make_unique<Model1_7>(params.a17, params.b1, params.b2, params.b3);
    case PlantKind::Nonlinear29:
        return std::make_unique<Model2_9>(params.a29, params.b29);
    case PlantKind::Decay31:
        return std::make_unique<Model3_1>(params.a31, params.dt31, params.y0Decay);
    default:
        return std::make_unique<DrivenModel3_1>(params.a31, params.b31, params.dt31, params.y0Driven);
    }
}

std::string plantName(PlantKind kind) {
    switch (kind) {
    case PlantKind::Linear17:    return "Linear_1_7";
    case PlantKind::Nonlinear29: return "Nonlinear_2_9";
    case PlantKind::Decay31:     return "DiffEquation_3_1";
    default:                     return "DiffEquation_3_1_driven";
    }
}

double plantTimeStep(PlantKind kind, const PlantParams& params) {
    return (kind == PlantKind::Decay31 || kind == PlantKind::Driven31) ? params.dt31 : 1.0;
}

bool plantFromMenu(int menuItem, PlantKind& kind) {
    if (menuItem < 1 || menuItem > kPlantCount) {
        return false;
    }
    kind = static_cast<PlantKind>(menuItem);
    return true;
}
