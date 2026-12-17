#include "Report.h"

#include <fstream>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>

namespace lab01 {
namespace {

/** @brief Создать родительский каталог файла, если его ещё нет. */
void prepareParent(const std::filesystem::path& path) {
    const auto parent = path.parent_path();
    if (parent.empty()) {
        return;
    }
    std::error_code error;
    std::filesystem::create_directories(parent, error);
    if (error) {
        throw std::runtime_error("Cannot create directory: " + parent.string());
    }
}

/** @brief Открыть файл для записи или выбросить понятную ошибку. */
std::ofstream openForWriting(const std::filesystem::path& path) {
    prepareParent(path);
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open file for writing: " + path.string());
    }
    file.imbue(std::locale::classic());
    return file;
}

} // namespace

void printTable(const RunResult& result, std::ostream& output) {
    output << "\n>>> " << result.modelTitle << " / " << result.signalTitle << " input\n";
    output << "+------+------------+--------------+\n";
    output << "| step |       u(t) |       y(t+1) |\n";
    output << "+------+------------+--------------+\n";
    for (const auto& sample : result.samples) {
        output << '|' << std::setw(6) << sample.step
               << " |" << std::fixed << std::setprecision(4) << std::setw(11) << sample.input
               << " |" << std::setw(13) << sample.output << " |\n";
    }
    output << "+------+------------+--------------+\n";
}

void writeCsv(const std::filesystem::path& path, const RunResult& result) {
    std::ofstream file = openForWriting(path);
    file << "step,u,y\n" << std::setprecision(17);
    for (const auto& sample : result.samples) {
        file << sample.step << ',' << sample.input << ',' << sample.output << '\n';
    }
    if (!file) {
        throw std::runtime_error("Failed while writing CSV: " + path.string());
    }
}

void printSummaryTable(const std::vector<RunSummary>& summaries, std::ostream& output) {
    output << "\n=== Summary of simulation runs ===\n";
    output << "+----------------+----------+------------+------------+------------+\n";
    output << "| Model          | Signal   |      min y |      max y |    final y |\n";
    output << "+----------------+----------+------------+------------+------------+\n";
    for (const auto& run : summaries) {
        output << "| " << std::left << std::setw(14) << run.modelTag << std::right
               << " | " << std::left << std::setw(8) << run.signalTag << std::right
               << " | " << std::fixed << std::setprecision(5) << std::setw(10) << run.minOutput
               << " | " << std::setw(10) << run.maxOutput
               << " | " << std::setw(10) << run.finalOutput << " |\n";
    }
    output << "+----------------+----------+------------+------------+------------+\n";
}

void writeSummaryCsv(const std::filesystem::path& path,
                     const std::vector<RunSummary>& summaries) {
    std::ofstream file = openForWriting(path);
    file << "model,signal,min_y,max_y,final_y,csv_file\n" << std::setprecision(17);
    for (const auto& run : summaries) {
        file << run.modelTag << ',' << run.signalTag << ',' << run.minOutput << ','
             << run.maxOutput << ',' << run.finalOutput << ',' << run.csvFile << '\n';
    }
    if (!file) {
        throw std::runtime_error("Failed while writing summary: " + path.string());
    }
}

void writeLastRun(const std::filesystem::path& path,
                  const std::vector<RunSummary>& summaries) {
    std::ofstream file = openForWriting(path);
    for (const auto& run : summaries) {
        file << run.csvFile << '\n';
    }
    if (!file) {
        throw std::runtime_error("Failed while writing last_run.txt: " + path.string());
    }
}

} // namespace lab01
