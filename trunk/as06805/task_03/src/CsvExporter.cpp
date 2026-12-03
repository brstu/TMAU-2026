#include "CsvExporter.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace tmau::control {

namespace {

void ensureParentDirectory(const std::filesystem::path& path) {
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::error_code error;
        std::filesystem::create_directories(parent, error);
        if (error) {
            throw std::runtime_error("CSV: cannot create directory " + parent.string() +
                                     ": " + error.message());
        }
    }
}

std::string escapeCsv(const std::string& value) {
    if (value.find_first_of(",\"\n\r") == std::string::npos) {
        return value;
    }
    std::string escaped = "\"";
    for (char ch : value) {
        if (ch == '"') {
            escaped += '"';
        }
        escaped += ch;
    }
    escaped += '"';
    return escaped;
}

}  // namespace

std::string formatCsvNumber(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

void writeSimulationCsv(const std::filesystem::path& path,
                        const SimulationResult& result) {
    ensureParentDirectory(path);
    std::ofstream out(path);
    if (!out.is_open()) {
        throw std::runtime_error("CSV: cannot open file " + path.string());
    }

    out << "step,time_s,setpoint,output,control,error,saturated\n";
    for (const Sample& sample : result.samples) {
        out << sample.index << ','
            << formatCsvNumber(sample.time) << ','
            << formatCsvNumber(sample.setpoint) << ','
            << formatCsvNumber(sample.output) << ','
            << formatCsvNumber(sample.control) << ','
            << formatCsvNumber(sample.error) << ','
            << (sample.saturated ? 1 : 0) << '\n';
    }
    if (!out) {
        throw std::runtime_error("CSV: write error for " + path.string());
    }
}

void writeSummaryCsv(const std::filesystem::path& path,
                     const std::vector<SummaryRecord>& records) {
    ensureParentDirectory(path);
    std::ofstream out(path);
    if (!out.is_open()) {
        throw std::runtime_error("CSV: cannot open file " + path.string());
    }

    out << "scenario,plant,mode,law,setpoint,kp,ki,kd,samples,duration_s,"
           "overshoot_pct,settling_time_s,settled,steady_state_error,iae,ise,"
           "max_abs_u,saturated_steps,final_output,termination,file\n";

    for (const SummaryRecord& record : records) {
        out << escapeCsv(record.scenario) << ','
            << escapeCsv(record.plant) << ','
            << escapeCsv(record.mode) << ','
            << escapeCsv(record.law) << ','
            << formatCsvNumber(record.setpoint) << ','
            << formatCsvNumber(record.gains.kp) << ','
            << formatCsvNumber(record.gains.ki) << ','
            << formatCsvNumber(record.gains.kd) << ','
            << record.sampleCount << ','
            << formatCsvNumber(record.duration) << ','
            << formatCsvNumber(record.metrics.overshootPercent) << ','
            << formatCsvNumber(record.metrics.settlingTime) << ','
            << (record.metrics.settled ? 1 : 0) << ','
            << formatCsvNumber(record.metrics.steadyStateError) << ','
            << formatCsvNumber(record.metrics.iae) << ','
            << formatCsvNumber(record.metrics.ise) << ','
            << formatCsvNumber(record.metrics.maxAbsControl) << ','
            << record.metrics.saturatedSteps << ','
            << formatCsvNumber(record.metrics.finalOutput) << ','
            << escapeCsv(record.termination) << ','
            << escapeCsv(record.file) << '\n';
    }
    if (!out) {
        throw std::runtime_error("CSV: write error for " + path.string());
    }
}

}  // namespace tmau::control
