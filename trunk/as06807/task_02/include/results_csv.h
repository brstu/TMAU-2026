#ifndef TASK02_RESULTS_CSV_HPP
#define TASK02_RESULTS_CSV_HPP

#include <array>
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>

#include "SimulationResult.h"

class CsvFileError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

inline std::string inputTypeToString(InputType type)
{
    static constexpr std::array<const char*, 3> labels{
        "Step", "Impulse", "Harmonic"};

    if (const auto value = static_cast<unsigned>(type);
        value >= 1 && value <= 3)
    {
        return labels[value - 1];
    }
    return "Unknown";
}

inline void saveResultToCsv(const SimulationResult& result,
                            const std::string& filename)
{
    std::ofstream stream(filename, std::ios::out | std::ios::trunc);
    if (!stream)
        throw CsvFileError("Cannot create CSV file");

    stream << "Model,InputType,Step,U,Y\n";

    const auto typeName = inputTypeToString(result.type);
    for (std::size_t index = 0; index < result.y.size(); ++index)
    {
        stream << result.modelName << ',' << typeName << ','
               << index << ',' << result.u[index] << ','
               << result.y[index] << '\n';
    }
}

#endif // TASK02_RESULTS_CSV_HPP
