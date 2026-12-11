#include "PlantFactory.h"

#include <cmath>
#include <stdexcept>

#include "FrictionPlant.h"
#include "LinearPlant.h"
#include "OdePlant.h"

namespace tmau::control {

const PlantDefaults& defaultsFor(PlantKind kind) {
    static const PlantDefaults linear{
        PlantKind::LinearSecondOrder, {0.5, 0.2, 0.02}, 2.0, 1.0};
    static const PlantDefaults friction{
        PlantKind::Friction, {2.5, 0.3, 0.1}, 1.5, 1.0};
    static const PlantDefaults ode{
        PlantKind::FirstOrderOde, {2.0, 1.5, 0.05}, 2.0, 0.1};

    switch (kind) {
    case PlantKind::LinearSecondOrder:
        return linear;
    case PlantKind::Friction:
        return friction;
    case PlantKind::FirstOrderOde:
        return ode;
    }
    throw std::invalid_argument("PlantFactory: unknown plant kind");
}

std::unique_ptr<IPlant> createPlant(PlantKind kind, double sampleTime) {
    if (!std::isfinite(sampleTime) || sampleTime < 0.0) {
        throw std::invalid_argument("PlantFactory: sampleTime must be non-negative");
    }

    const PlantDefaults& defaults = defaultsFor(kind);
    const double dt = sampleTime == 0.0 ? defaults.sampleTime : sampleTime;

    switch (kind) {
    case PlantKind::LinearSecondOrder:
        return std::make_unique<LinearPlant>(0.5, 0.1, 1.0, dt);
    case PlantKind::Friction:
        return std::make_unique<FrictionPlant>(0.8, 0.5, dt);
    case PlantKind::FirstOrderOde:
        return std::make_unique<OdePlant>(0.1, 1.0, dt);
    }
    throw std::invalid_argument("PlantFactory: unknown plant kind");
}

}  // namespace tmau::control
