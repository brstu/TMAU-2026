#pragma once
// Запуск plot.py (Python + Matplotlib) для построения графиков по csv-файлам.
#include <string>
#include <vector>

// argv0 — путь к исполняемому файлу: plot.py ищется рядом с ним.
void showPlots(const char* argv0, const std::vector<std::string>& csvFiles);
