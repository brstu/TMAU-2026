#include "CSVExporter.h"
#include <fstream>

bool CSVExporter::export_closed_loop(const std::string& filename,
                                     const std::vector<SimStep>& data) {
    std::ofstream f(filename);
    if (!f.is_open()) {
        return false;
    }

    f << "step,time,w,e,u,y,disturbance\n";
    for (const auto& s : data) {
        f << s.step << ','
          << s.time << ','
          << s.w << ','
          << s.e << ','
          << s.u << ','
          << s.y << ','
          << s.disturbance << '\n';
    }
    return true;
}