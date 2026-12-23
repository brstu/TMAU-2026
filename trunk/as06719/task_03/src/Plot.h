#ifndef PLOT_H
#define PLOT_H

#include <string>
#include "Simulation.h"

/**
 * @brief Показывает переходный процесс через Python и matplotlib.
 * Данные передаются дочернему процессу через стандартный ввод, без CSV на диске.
 * @param result Результаты моделирования.
 * @param title Заголовок графика.
 * @param timeAxis Использовать время вместо номера шага.
 * @return true, если процесс построения графика завершился успешно.
 */
bool showPlot(const SimResult& result, const std::string& title, bool timeAxis);

#endif
