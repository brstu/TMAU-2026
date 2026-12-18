#include "Simulation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cstdio>
#ifndef _WIN32
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include <filesystem>
#include <optional>
#include <regex>
#include <locale>
#include <iomanip>
#include <iostream>
#include <stdexcept>

SimMetrics computeMetrics(const std::vector<SimRow>& rows, double dt) {
    SimMetrics m;
    if (rows.empty()) return m;

    const double w = rows.front().w;
    const double absW = std::fabs(w);
    const double band = 0.02 * absW;

    // Перерегулирование: максимальный заход за w в сторону движения
    if (absW > 1e-12) {
        const double dir = (w > 0.0) ? 1.0 : -1.0;
        double peak = rows.front().y * dir;
        for (const SimRow& r : rows) peak = std::max(peak, r.y * dir);
        m.overshootPercent = std::max(0.0, (peak - absW) / absW * 100.0);
    }

    // Время переходного процесса: после последнего выхода из коридора
    int lastOutside = -1;
    for (const SimRow& r : rows) {
        if (std::fabs(r.e) > band) lastOutside = r.step;
    }
    if (lastOutside < rows.back().step) {
        m.settlingStep = lastOutside + 1;
        m.settlingTime = m.settlingStep * dt;
    }

    m.finalError = std::fabs(rows.back().e);
    return m;
}

SimResult runSimulation(Model& plant, PidController& pid, const SimConfig& config) {
    const double dt = plant.timeStep();
    if (std::fabs(pid.params().dt - dt) > 1e-12) {
        throw std::invalid_argument("runSimulation: PID dt differs from plant time step");
    }
    if (config.mode == SimMode::FixedSteps && config.steps < 1) {
        throw std::invalid_argument("runSimulation: steps must be >= 1");
    }
    if (config.mode == SimMode::UntilSettled &&
        (config.epsilon < 0.0 || config.holdSteps < 1 || config.maxSteps < 1)) {
        throw std::invalid_argument("runSimulation: invalid epsilon/hold/max settings");
    }

    plant.reset();
    pid.reset();

    SimResult result;
    double y = plant.getY();
    int inBand = 0;

    const bool fixed = config.mode == SimMode::FixedSteps;
    const int limit = fixed ? config.steps : config.maxSteps;
    for (int k = 0; k < limit; ++k) {
        const double e = config.setpoint - y;
        const double u = pid.compute(e);
        result.rows.push_back({k, k * dt, config.setpoint, y, e, u});

        inBand = (std::fabs(e) <= config.epsilon) ? inBand + 1 : 0;
        result.finished = fixed ? k + 1 == limit : inBand >= config.holdSteps;
        if (result.finished || k + 1 == limit) {
            break;
        }
        y = plant.calculateNext(u);
    }

    result.metrics = computeMetrics(result.rows, dt);
    return result;
}

void printTable(std::ostream& out, const SimResult& result) {
    // Столбцы разделены символом табуляции (3 знака после запятой, чтобы
    // значения до 999.999 попадали в одну позицию табуляции и колонки не «плыли»)
    out << "Step\tt\tw\ty\te\tu\n";
    out << std::fixed << std::setprecision(3);
    for (const SimRow& r : result.rows) {
        out << r.step << '\t' << r.t << '\t' << r.w << '\t'
            << r.y << '\t' << r.e << '\t' << r.u << '\n';
    }
}

void printSummary(std::ostream& out, const SimResult& result) {
    const SimMetrics& m = result.metrics;
    out << std::fixed << std::setprecision(4);
    out << "Steps simulated   : " << result.rows.size() << '\n';
    out << "Stop condition met: " << (result.finished ? "yes" : "no") << '\n';
    out << "Overshoot, %      : " << std::setprecision(2) << m.overshootPercent << '\n';
    if (m.settlingStep >= 0) {
        out << "Settling step     : " << m.settlingStep << " (t = "
            << std::setprecision(2) << m.settlingTime << ")\n";
    } else {
        out << "Settling step     : not settled\n";
    }
    out << "Final |error|     : " << std::setprecision(4) << m.finalError << '\n';
}

void printCsv(std::ostream& out, const SimResult& result) {
    out.imbue(std::locale::classic());
    out << "step,t,w,y,e,u\n" << std::fixed << std::setprecision(6);
    for (const SimRow& r : result.rows) {
        out << r.step << ',' << r.t << ',' << r.w << ',' << r.y << ','
            << r.e << ',' << r.u << '\n';
    }
}

namespace {

namespace fs = std::filesystem;

// Only ordinary portable path components are allowed; no device names,
// alternate streams, control characters, traversal or trailing dots/spaces.
bool safeComponent(const fs::path& component) {
    static const std::regex allowed(R"([a-zA-Z0-9_-][a-zA-Z0-9_. -]*)");
    static const std::regex reserved(
        R"((CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\..*)?)", std::regex::icase);
    const auto name = component.string();
    return std::regex_match(name, allowed) && name.back() != '.' &&
           name.back() != ' ' && !std::regex_match(name, reserved);
}

// Keep each filesystem operation and its error check together, since
// filesystem calls update error_code independently.
bool isCanonicalDirectory(const fs::path& directory) {
    if (std::error_code directoryError;
        !fs::is_directory(directory, directoryError) || directoryError) {
        return false;
    }
    std::error_code canonicalError;
    const auto resolved = fs::canonical(directory, canonicalError);
    return !canonicalError && resolved == directory;
}

bool isSingleLink(const fs::path& file) {
    std::error_code linkError;
    const auto count = fs::hard_link_count(file, linkError);
    return !linkError && count == 1;
}

std::optional<fs::path> safeCsvDestination(const std::string& path) {
    const fs::path relative(path);
    if (relative.empty() || relative.has_root_path() || relative.extension() != ".csv") {
        return std::nullopt;
    }
    std::error_code ec;
    const auto workingDirectory = fs::current_path(ec);
    if (ec) {
        return std::nullopt;
    }
    auto destination = fs::canonical(workingDirectory, ec);
    if (ec) {
        return std::nullopt;
    }
    for (const auto& component : relative) {
        if (!safeComponent(component)) {
            return std::nullopt;
        }
        destination /= component;
        const auto status = fs::symlink_status(destination, ec);
        if (ec && ec != std::errc::no_such_file_or_directory) {
            return std::nullopt;
        }
        if (fs::is_symlink(status)) {
            return std::nullopt;
        }
        ec.clear();
    }
    if (!isCanonicalDirectory(destination.parent_path())) {
        return std::nullopt;
    }
    const auto status = fs::symlink_status(destination, ec);
    if (status.type() == fs::file_type::not_found) {
        return destination;
    }
    if (ec || !fs::is_regular_file(status) || !isSingleLink(destination)) {
        return std::nullopt;
    }
    return destination;
}

#ifndef _WIN32
// Resolve each component relative to an open directory, refusing symlinks
// even if a directory entry changes after validation.
int openCsvFile(const fs::path& relative) {
    int directory = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (directory < 0) {
        return -1;
    }
    for (const auto& component : relative.parent_path()) {
        const int next = openat(directory, component.c_str(),
                                O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        close(directory);
        if (next < 0) {
            return -1;
        }
        directory = next;
    }
    const int file = openat(directory, relative.filename().c_str(),
                            O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0600);
    close(directory);
    if (file < 0) {
        return -1;
    }
    if (struct stat status{}; fstat(file, &status) != 0 || !S_ISREG(status.st_mode) ||
        status.st_nlink != 1 || ftruncate(file, 0) != 0) {
        close(file);
        return -1;
    }
    return file;
}

bool writeValidatedCsv(const fs::path& relative, const SimResult& result) {
    std::ostringstream data;
    printCsv(data, result);
    const auto bytes = data.str();
    const int descriptor = openCsvFile(relative);
    if (descriptor < 0) {
        return false;
    }
    std::FILE* output = fdopen(descriptor, "wb");
    if (output == nullptr) {
        close(descriptor);
        return false;
    }
    const bool written = std::fwrite(bytes.data(), 1, bytes.size(), output) == bytes.size();
    return std::fclose(output) == 0 && written;
}
#endif

} // namespace

bool writeCsv(const std::string& path, const SimResult& result) {
    const auto destination = safeCsvDestination(path);
    if (!destination) {
        return false;
    }
#ifdef _WIN32
    std::ofstream file(*destination);
    if (!file) {
        return false;
    }
    printCsv(file, result);
    file.close();
    return static_cast<bool>(file);
#else
    std::error_code ec;
    const auto root = fs::canonical(fs::current_path(), ec);
    if (ec) {
        return false;
    }
    const auto relative = destination->lexically_relative(root);
    if (relative.empty() || relative.has_root_path()) {
        return false;
    }
    for (const auto& component : relative) {
        if (!safeComponent(component)) {
            return false;
        }
    }
    return writeValidatedCsv(relative, result);
#endif
}
