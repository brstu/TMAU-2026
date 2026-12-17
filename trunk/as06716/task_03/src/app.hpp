/**
 * @file app.hpp
 * @brief Главный сценарий программы.
 */
#pragma once

#include <filesystem>
#include <istream>
#include <ostream>


constexpr int MODEL_COUNT = 3;   ///< число доступных объектов управления

/**
 * @brief Запускает диалог, симуляцию, вывод таблицы, сохранение CSV и построение графика.
 *
 * Порядок ввода: объект, его коэффициенты, заданное значение g, коэффициенты
 * Kp, Ki, Kd, пределы u, режим симуляции (А или Б) и его параметр.
 *
 * @param in поток ввода
 * @param out поток вывода
 * @param docDir каталог, куда сохраняется results.csv
 * @param plotScript путь к plot.py; пустой путь - график не строится
 * @return 0 при успехе, 1 если результаты не удалось сохранить
 */
int runApp(std::istream& in, std::ostream& out, const std::filesystem::path& docDir,
           const std::filesystem::path& plotScript = {});
