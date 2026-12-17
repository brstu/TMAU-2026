#include "CSVExporter.h"
#include <fstream>

bool CSVExporter::export_closed_loop(const std::string& filename, const std::vector<SimStep>& data) {
    std::ofstream f(filename);
    if (!f.is_open()) return false;
    
    f << "step,w,e,u,y\n";
    for (const auto& d : data) {
        f << d.step << "," << d.w << "," << d.e << "," << d.u << "," << d.y << "\n";
    }
    return true;
}