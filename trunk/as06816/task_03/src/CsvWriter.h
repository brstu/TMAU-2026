#ifndef CSV_WRITER_H
#define CSV_WRITER_H
#include "Simulation.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>

/** @brief Экспортирует отсчёты в CSV с разделителем ';' и точкой в дробях. */
inline bool writeSimulationCsv(const std::filesystem::path& file,
                               const SimulationResult& result) {
    std::ofstream out(file);
    if (!out) return false;
    out.imbue(std::locale::classic());
    out << "k;t;g;y;e;u;y_open\n" << std::setprecision(15);
    for (const auto& p : result.points)
        out << p.k << ';' << p.t << ';' << p.g << ';' << p.y << ';'
            << p.e << ';' << p.u << ';' << p.yOpen << '\n';
    return static_cast<bool>(out);
}
#endif
