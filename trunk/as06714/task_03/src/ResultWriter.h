/**
 * @file ResultWriter.h
 * @brief Табличный вывод результатов симуляции в консоль и в CSV-файл.
 */
#ifndef RESULT_WRITER_H
#define RESULT_WRITER_H

#include <ostream>
#include <string>
#include <vector>

#include "ClosedLoop.h"

/**
 * @brief Печатает таблицу тактов с фиксированной шириной столбцов.
 *
 * Столбцы: k, t, w, y, e, u.
 *
 * @param out     поток вывода
 * @param samples такты симуляции
 * @param maxRows сколько строк печатать (0 — все); при обрезке
 *                печатается начало и последняя строка
 */
void printTable(std::ostream& out, const std::vector<LoopSample>& samples, size_t maxRows = 0);

/**
 * @brief Записывает такты в CSV (разделитель — запятая, заголовок k,t,w,y,e,u).
 * @param out     поток вывода
 * @param samples такты симуляции
 */
void writeCsv(std::ostream& out, const std::vector<LoopSample>& samples);

/**
 * @brief Записывает такты в CSV-файл.
 * @param path    путь к файлу (каталоги создаются автоматически)
 * @param samples такты симуляции
 * @return true при успешной записи
 */
bool writeCsvFile(const std::string& path, const std::vector<LoopSample>& samples);

/**
 * @brief Печатает показатели качества одной строкой.
 * @param out     поток вывода
 * @param metrics показатели качества
 */
void printMetrics(std::ostream& out, const QualityMetrics& metrics);

#endif // RESULT_WRITER_H
