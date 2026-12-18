#include "PlantFactory.h"

#include "Model1_9.h"
#include "Model2_3.h"
#include "Model3_7.h"

std::unique_ptr<Model> makePlant(PlantType type) {
    switch (type) {
    case PlantType::Linear:
        return std::unique_ptr<Model>(new Model1_9(0.6, 0.2, 0.05, 0.3));
    case PlantType::Nonlinear:
        return std::unique_ptr<Model>(new Model2_3(0.8, 0.005, 0.5));
    case PlantType::DiffEquation:
    default:
        return std::unique_ptr<Model>(new Model3_7(-1.0, 0.5, 0.1));
    }
}

PidParams defaultPid(PlantType type) {
    PidParams p;
    p.dt = makePlant(type)->timeStep();
    p.uMin = 0.0;
    p.uMax = 100.0;
    switch (type) {
    case PlantType::Linear:       p.kp = 1.5; p.ki = 0.2; p.kd = 0.0; break;
    case PlantType::Nonlinear:    p.kp = 1.0; p.ki = 0.5; p.kd = 0.5; break;
    case PlantType::DiffEquation: p.kp = 5.0; p.ki = 5.0; p.kd = 0.1; break;
    }
    return p;
}

std::string plantLabel(PlantType type) {
    switch (type) {
    case PlantType::Linear:    return "Linear_1_9";
    case PlantType::Nonlinear: return "Nonlinear_2_3";
    default:                   return "DiffEquation_3_7";
    }
}
