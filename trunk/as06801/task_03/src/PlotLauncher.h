#pragma once
/**
 * @file PlotLauncher.h
 * @brief Запуск Python-скрипта plot.py (Matplotlib) для построения графиков.
 */

#include <string>
#include <vector>

namespace tmau::as06801 {

/**
 * @brief Запускает plot.py без командной оболочки.
 * @param exePath Путь к исполняемому файлу: plot.py ищется рядом с ним.
 * @param args Аргументы командной строки для plot.py (кроме имени скрипта).
 * @param showWindow Открыть ли окно с графиком (добавляет --show).
 * @return true, если скрипт завершился успешно.
 */
bool runPlotScript(const std::string& exePath, const std::vector<std::string>& args,
                   bool showWindow);

}  // namespace tmau::as06801
