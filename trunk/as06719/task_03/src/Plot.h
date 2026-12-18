/**
 * @file Plot.h
 * @brief Показ графика переходного процесса сразу после запуска программы.
 */
#ifndef PLOT_H
#define PLOT_H

#include <string>

#include "Simulation.h"

/**
 * @brief Открыть окно с графиком y(t) и u(t) для только что выполненной симуляции.
 *
 * Вызывает `src/plot.py` (Python + matplotlib) и ждёт, пока окно закроют.
 * Картинка в файл не сохраняется. Если CSV не был сохранён пользователем,
 * данные временно записываются в каталог для временных файлов и затем удаляются.
 *
 * Отсутствие Python, matplotlib или скрипта не считается ошибкой программы:
 * печатается предупреждение, а результаты в консоли и CSV остаются.
 *
 * @param result   Результат симуляции.
 * @param title    Заголовок графика (только латиница, без кавычек).
 * @param timeAxis @c true — по оси X время t, @c false — номер шага.
 * @param csvPath  Уже сохранённый CSV или пустая строка.
 * @return @c true, если окно с графиком было показано.
 */
bool showPlot(const SimResult& result, const std::string& title, bool timeAxis,
              const std::string& csvPath);

#endif // PLOT_H
