/**
 * @file csv_writer.cpp
 * @brief Implementation of tabular and CSV output.
 */
#include "csv_writer.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <string_view>

namespace tmau {

namespace {

/**
 * @brief Count UTF-8 code points (not bytes) in a string.
 *
 * The standard @c std::setw counts bytes, which breaks alignment of Russian
 * table headers because every Cyrillic character occupies two bytes in UTF-8.
 * This helper lets the table writer pad strings by visible character count.
 *
 * @param text UTF-8 text.
 * @return Number of code points.
 */
std::size_t utf8Length(std::string_view text) {
    std::size_t length = 0;
    for (const unsigned char byte : text) {
        if ((byte & 0xC0u) != 0x80u) {
            ++length;
        }
    }
    return length;
}

/**
 * @brief Pad a UTF-8 string on the right to a visible width.
 * @param text Source text.
 * @param width Desired number of code points.
 * @return Padded string.
 */
std::string padRight(std::string_view text, std::size_t width) {
    std::string result(text);
    const std::size_t length = utf8Length(text);
    if (length < width) {
        result.append(width - length, ' ');
    }
    return result;
}

/**
 * @brief Pad a UTF-8 string on the left to a visible width.
 * @param text Source text.
 * @param width Desired number of code points.
 * @return Padded string.
 */
std::string padLeft(std::string_view text, std::size_t width) {
    const std::size_t length = utf8Length(text);
    if (length >= width) {
        return std::string(text);
    }
    return std::string(width - length, ' ') + std::string(text);
}

/**
 * @brief Create all parent directories of a file path.
 * @param path Destination file path.
 * @return Empty string on success, error message on failure.
 */
std::string ensureParentDirectory(const std::string& path) {
    const std::filesystem::path filePath(path);
    const std::filesystem::path parent = filePath.parent_path();
    if (parent.empty()) {
        return {};
    }

    std::error_code ec;
    std::filesystem::create_directories(parent, ec);
    if (ec) {
        return "Cannot create directory '" + parent.string() + "': " + ec.message();
    }
    return {};
}

} // namespace

void printTable(std::ostream& os, const SimulationResult& result) {
    os << std::string(118, '=') << '\n';
    os << "  Результаты моделирования САУ с ПИД-регулятором\n";
    os << std::string(118, '=') << '\n';
    os << padRight("Шаг", 8)
       << padLeft("t, c", 10)
       << padLeft("Задание", 11)
       << padLeft("y", 11)
       << padLeft("e", 11)
       << padLeft("u", 11)
       << padLeft("P", 11)
       << padLeft("I", 11)
       << padLeft("D", 11)
       << padLeft("Насыщ.", 8)
       << '\n';
    os << std::string(118, '-') << '\n';

    os << std::fixed;
    for (const SimulationSample& sample : result.samples) {
        os << std::left << std::setw(8) << sample.step
           << std::right << std::setw(10) << std::setprecision(3) << sample.time
           << std::setw(11) << std::setprecision(4) << sample.setpoint
           << std::setw(11) << std::setprecision(4) << sample.y
           << std::setw(11) << std::setprecision(4) << sample.error
           << std::setw(11) << std::setprecision(4) << sample.u
           << std::setw(11) << std::setprecision(4) << sample.p
           << std::setw(11) << std::setprecision(4) << sample.i
           << std::setw(11) << std::setprecision(4) << sample.d
           << std::setw(8) << (sample.saturated ? "да" : "нет")
           << '\n';
    }
    os << std::string(118, '=') << '\n';
    os << "Шагов: " << result.stepsExecuted
       << ", конечная ошибка: " << std::setprecision(6) << result.finalError;
    if (result.mode == SimulationMode::UntilSteady) {
        os << ", установившийся режим: "
           << (result.steadyReached ? "достигнут" : "не достигнут");
    }
    os << '\n';
}

bool writeCsv(const std::string& path, const SimulationResult& result,
              std::string* error) {
    const std::string directoryError = ensureParentDirectory(path);
    if (!directoryError.empty()) {
        if (error != nullptr) {
            *error = directoryError;
        }
        return false;
    }

    std::ofstream file(path);
    if (!file.is_open()) {
        if (error != nullptr) {
            *error = "Cannot open file '" + path + "' for writing";
        }
        return false;
    }

    file << "step,time_s,setpoint,y,error,u,p,i,d,saturated\n";
    file << std::setprecision(12);
    for (const SimulationSample& sample : result.samples) {
        file << sample.step << ','
             << sample.time << ','
             << sample.setpoint << ','
             << sample.y << ','
             << sample.error << ','
             << sample.u << ','
             << sample.p << ','
             << sample.i << ','
             << sample.d << ','
             << (sample.saturated ? 1 : 0) << '\n';
    }

    if (!file) {
        if (error != nullptr) {
            *error = "Failed while writing file '" + path + "'";
        }
        return false;
    }

    return true;
}

bool writeTextTable(const std::string& path, const SimulationResult& result,
                    std::string* error) {
    const std::string directoryError = ensureParentDirectory(path);
    if (!directoryError.empty()) {
        if (error != nullptr) {
            *error = directoryError;
        }
        return false;
    }

    std::ofstream file(path);
    if (!file.is_open()) {
        if (error != nullptr) {
            *error = "Cannot open file '" + path + "' for writing";
        }
        return false;
    }

    printTable(file, result);
    if (!file) {
        if (error != nullptr) {
            *error = "Failed while writing file '" + path + "'";
        }
        return false;
    }
    return true;
}

} // namespace tmau
