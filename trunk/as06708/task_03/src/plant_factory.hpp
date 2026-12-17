/**
 * @file plant_factory.hpp
 * @brief Factory for the mathematical models developed in laboratory work No. 1.
 *
 * The factory does not modify the original models: it includes
 * @c model_realizations.hpp from @c ../task_01/src and creates the
 * corresponding @c IModel implementation.  This keeps a single source of
 * truth for the plant equations and reuses the code from the previous task.
 */
#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "model.hpp"

namespace tmau {

/**
 * @brief Supported plant models from laboratory work No. 1.
 */
enum class PlantType {
    Linear = 1,       ///< Generalized autoregressive linear model (Model 1.8).
    Nonlinear = 2,    ///< Actuator saturation non-linearity (Model 2.2).
    Differential = 3  ///< Cubic growth differential equation (Model 3.6).
};

/**
 * @brief Parameters of all plant models.
 *
 * Only the fields belonging to the selected @ref PlantType are used.
 * The defaults are chosen so that every plant has unity or near-unity static
 * gain and can be regulated by the same PID controller family.
 */
struct PlantConfig {
    PlantType type = PlantType::Linear; ///< Selected plant.

    // Linear model: y[k+1] = a1*y[k] + a2*y[k-1] + b1*u[k] + b2*u[k-1]
    double a1 = 0.8;   ///< Coefficient @f$a_1@f$ of the linear model.
    double a2 = 0.1;   ///< Coefficient @f$a_2@f$ of the linear model.
    double b1 = 0.12;  ///< Coefficient @f$b_1@f$ of the linear model.
    double b2 = 0.04;  ///< Coefficient @f$b_2@f$ of the linear model.

    // Non-linear model: y[k+1] = a*y[k] + b*sat(u[k])
    double nonlinearA = 0.85; ///< Coefficient @f$a@f$ of the non-linear model.
    double nonlinearB = 0.15; ///< Coefficient @f$b@f$ of the non-linear model.
    double actuatorMin = -5.0;///< Internal saturation lower bound @f$U_{\min}@f$.
    double actuatorMax = 5.0; ///< Internal saturation upper bound @f$U_{\max}@f$.

    // Differential model: y' = a*y^3 + b*u, integrated by the explicit Euler method
    double differentialA = -0.02; ///< Coefficient @f$a@f$ of the differential model.
    double differentialB = 0.1;   ///< Coefficient @f$b@f$ of the differential model.
    double differentialDt = 0.1;  ///< Euler integration step @f$dt@f$, s.
};

/**
 * @brief Create a plant model according to the configuration.
 * @param config Plant type and coefficients.
 * @return Owning pointer to the selected @c IModel implementation.
 * @throws std::invalid_argument if the configuration contains invalid values.
 */
std::unique_ptr<IModel> createPlant(const PlantConfig& config);

/**
 * @brief Get the human-readable Russian name of a plant type.
 * @param type Plant type.
 * @return Name used in the console report and CSV metadata.
 */
std::string_view plantTypeName(PlantType type) noexcept;

/**
 * @brief Get the default configuration for a plant type.
 * @param type Plant type.
 * @return Configuration with coefficients recommended for the laboratory work.
 */
PlantConfig defaultPlantConfig(PlantType type) noexcept;

} // namespace tmau
