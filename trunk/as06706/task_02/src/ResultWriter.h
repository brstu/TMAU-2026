#pragma once

#include "Simulator.h"

#include <iosfwd>
#include <string>

/// Вывод результатов моделирования в консоль и CSV.
class ResultWriter {
public:
    static void printTable(std::ostream& out, const SimulationResult& result);
    static bool writeCsv(const std::string& path,
                         const SimulationResult& result,
                         const std::string& modelName,
                         const std::string& signalName);
};
