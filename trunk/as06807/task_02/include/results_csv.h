#ifndef TASK02_RESULTS_CSV_HPP
#define TASK02_RESULTS_CSV_HPP

#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>

#include "SimulationResult.h"

class CsvFileError : public std::runtime_error
{
public:
    explicit CsvFileError(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

inline std::string inputTypeToString(InputType type)
{
    static const char* const labels[] = {"Step", "Impulse", "Harmonic"};
    const unsigned value = static_cast<unsigned>(type);
    if (value >= 1 && value <= 3)
        return labels[value - 1];
    return "Unknown";
}

inline void saveResultToCsv(const SimulationResult& result,
                            const std::string& filename)
{
    std::ofstream stream(filename, std::ios::out | std::ios::trunc);
    if (!stream)
        throw CsvFileError("Cannot create CSV file");

    stream << "Model,InputType,Step,U,Y\n";

    const std::string typeName = inputTypeToString(result.type);
    for (std::size_t index = 0; index < result.y.size(); ++index)
    {
        stream << result.modelName << ',' << typeName << ','
               << index << ',' << result.u[index] << ','
               << result.y[index] << '\n';
    }
}
#endif // TASK02_RESULTS_CSV_HPP