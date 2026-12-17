/**
 * @file results.hpp
 * @brief Вывод результатов симуляции: таблица в консоль, CSV-файл и график.
 */
#pragma once

#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

#include "simulator.hpp"


/// @brief Печатает результаты в виде таблицы (tau, t, g, u, y, e).
void printTable(std::ostream& out, const std::string& model, const std::vector<Sample>& samples);

/// @brief Записывает результаты в поток в формате CSV: model,tau,t,g,u,y,e.
void writeCsv(std::ostream& out, const std::string& model, const std::vector<Sample>& samples);

/// @brief Сохраняет результаты в CSV-файл, создавая каталог при необходимости.
/// @return false, если файл не удалось записать
bool saveCsv(const std::filesystem::path& file, const std::string& model, const std::vector<Sample>& samples);

/**
 * @brief Строит график переходного процесса: запускает Python/Matplotlib (plot.py).
 * @param script путь к plot.py
 * @param csv путь к CSV-файлу с результатами
 * @return true, если скрипт завершился успешно
 */
bool plotResults(const std::filesystem::path& script, const std::filesystem::path& csv);
