#pragma once
#include <string>
#include <vector>
#include "SimulationEngine.h"

class CSVExporter {
public:
    static bool export_closed_loop(const std::string& filename,
                                   const std::vector<SimStep>& data);
};