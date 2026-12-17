#include "results.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <ostream>

namespace {

constexpr int PRECISION = 6;

#ifdef _WIN32
constexpr const char* PYTHON = "python";
#else
constexpr const char* PYTHON = "python3";
#endif

}  // namespace


void printTable(std::ostream& out, const std::string& model, const std::vector<Sample>& samples) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << std::fixed << std::setprecision(PRECISION);

    out << "\nМодель: " << model << "\n"
        << std::setw(6) << "tau" << std::setw(12) << "t" << std::setw(12) << "g"
        << std::setw(14) << "u" << std::setw(14) << "y" << std::setw(14) << "e" << "\n";
    for (const Sample& s : samples) {
        out << std::setw(6) << s.tau << std::setw(12) << s.t << std::setw(12) << s.g
            << std::setw(14) << s.u << std::setw(14) << s.y << std::setw(14) << s.e << "\n";
    }

    out.flags(flags);
    out.precision(precision);
}

void writeCsv(std::ostream& out, const std::string& model, const std::vector<Sample>& samples) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << std::fixed << std::setprecision(PRECISION);

    out << "model,tau,t,g,u,y,e\n";
    for (const Sample& s : samples) {
        out << model << ',' << s.tau << ',' << s.t << ',' << s.g << ',' << s.u << ',' << s.y << ',' << s.e << '\n';
    }

    out.flags(flags);
    out.precision(precision);
}

bool saveCsv(const std::filesystem::path& file, const std::string& model, const std::vector<Sample>& samples) {
    std::error_code error;
    if (file.has_parent_path()) {
        std::filesystem::create_directories(file.parent_path(), error);
    }

    std::ofstream csv(file);
    if (error || !csv) {
        return false;
    }
    writeCsv(csv, model, samples);

    return static_cast<bool>(csv);
}

bool plotResults(const std::filesystem::path& script, const std::filesystem::path& csv) {
    std::string command = std::string(PYTHON) + " \"" + script.string() + "\" \"" + csv.string() + "\"";
#ifdef _WIN32
    command = "\"" + command + "\"";   // cmd.exe strips the outer quotes
#endif

    return std::system(command.c_str()) == 0;
}
