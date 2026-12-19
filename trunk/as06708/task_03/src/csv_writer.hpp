/**
 * @file csv_writer.hpp
 * @brief Strict tabular output of simulation results.
 *
 * The module provides three representations of the same data:
 * - a console table with fixed column widths;
 * - a comma-separated values (CSV) file for spreadsheets and plotting;
 * - a plain-text table for reports and logs.
 */
#pragma once

#include <iosfwd>
#include <string>

#include "simulation.hpp"

namespace tmau {

/**
 * @brief Print a simulation result as a fixed-width table.
 * @param os Output stream (usually @c std::cout).
 * @param result Simulation log.
 */
void printTable(std::ostream& os, const SimulationResult& result);

/**
 * @brief Write a simulation result to a CSV file.
 *
 * The header is:
 * @code
 * step,time_s,setpoint,y,error,u,p,i,d,saturated
 * @endcode
 *
 * Missing parent directories are created automatically.
 *
 * @param path Destination file path.
 * @param result Simulation log.
 * @param error Optional output parameter with a human-readable error message.
 * @return @c true on success, @c false on failure.
 */
bool writeCsv(const std::string& path, const SimulationResult& result,
              std::string* error = nullptr);

/**
 * @brief Write a simulation result to a plain-text fixed-width table.
 * @param path Destination file path.
 * @param result Simulation log.
 * @param error Optional output parameter with a human-readable error message.
 * @return @c true on success, @c false on failure.
 */
bool writeTextTable(const std::string& path, const SimulationResult& result,
                    std::string* error = nullptr);

} // namespace tmau
