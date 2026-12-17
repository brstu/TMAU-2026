#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "run.hpp"

/// Напечатать таблицу tau / u / y в поток.
void printTable(std::ostream& out, const std::vector<Point>& table);

/// Сохранить таблицу в CSV (разделитель ";").
bool saveCsv(const std::string& path, const std::vector<Point>& table);
