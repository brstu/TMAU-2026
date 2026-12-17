/**
 * @file plant_factory.cpp
 * @brief Implementation of the plant factory.
 */
#include "plant_factory.hpp"

#include <cmath>
#include <stdexcept>

// The original models from laboratory work No. 1 are reused without changes.
#include "model_realizations.hpp"

namespace tmau {

namespace {

/**
 * @brief Validate a coefficient used by a plant model.
 * @param value Value to check.
 * @param name Parameter name for the error message.
 * @throws std::invalid_argument if @p value is not finite.
 */
void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("Plant parameter '") + name +
                                    "' must be a finite number");
    }
}

} // namespace

std::unique_ptr<IModel> createPlant(const PlantConfig& config) {
    switch (config.type) {
    case PlantType::Linear:
        requireFinite(config.a1, "a1");
        requireFinite(config.a2, "a2");
        requireFinite(config.b1, "b1");
        requireFinite(config.b2, "b2");
        return std::make_unique<LinearModel>(config.a1, config.a2,
                                             config.b1, config.b2);

    case PlantType::Nonlinear:
        requireFinite(config.nonlinearA, "nonlinearA");
        requireFinite(config.nonlinearB, "nonlinearB");
        requireFinite(config.actuatorMin, "actuatorMin");
        requireFinite(config.actuatorMax, "actuatorMax");
        if (config.actuatorMin > config.actuatorMax) {
            throw std::invalid_argument(
                "Plant parameter 'actuatorMin' must not exceed 'actuatorMax'");
        }
        return std::make_unique<NoneLinearModel>(
            config.nonlinearA, config.nonlinearB,
            config.actuatorMin, config.actuatorMax);

    case PlantType::Differential:
        requireFinite(config.differentialA, "differentialA");
        requireFinite(config.differentialB, "differentialB");
        requireFinite(config.differentialDt, "differentialDt");
        if (config.differentialDt <= 0.0) {
            throw std::invalid_argument(
                "Plant parameter 'differentialDt' must be positive");
        }
        return std::make_unique<SimpleDifferentialModel>(
            config.differentialA, config.differentialB,
            config.differentialDt);
    }

    throw std::invalid_argument("Unknown plant type");
}

std::string_view plantTypeName(PlantType type) noexcept {
    switch (type) {
    case PlantType::Linear:
        return "Линейная модель (Model 1.8)";
    case PlantType::Nonlinear:
        return "Нелинейная модель (Model 2.2)";
    case PlantType::Differential:
        return "Дифференциальная модель (Model 3.6)";
    }
    return "Неизвестная модель";
}

PlantConfig defaultPlantConfig(PlantType type) noexcept {
    PlantConfig config;
    config.type = type;
    return config;
}

} // namespace tmau
