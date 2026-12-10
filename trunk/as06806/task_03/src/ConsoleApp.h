/**
 * @file ConsoleApp.h
 * @brief Интерактивное консольное приложение САУ с ПИД-регулятором.
 */

#pragma once

#include <istream>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>

#include "ClosedLoopSimulator.h"
#include "Model.h"

/**
 * @class ConsoleApp
 * @brief Управляет консольным диалогом выбора объекта, настройки ПИД и режима симуляции.
 */
class ConsoleApp {
public:
    /**
     * @brief Создаёт экземпляр консольного приложения на заданных потоках ввода-вывода.
     * @param in Поток ввода (по умолчанию std::cin).
     * @param out Поток вывода (по умолчанию std::cout).
     */
    ConsoleApp(std::istream& in, std::ostream& out);

    /**
     * @brief Запускает полный сценарий моделирования и сохраняет CSV-результат.
     * @param csvPath Путь к файлу CSV для экспорта (если пуст, запись не выполняется).
     * @return Код завершения: 0 при успехе, 1 при ошибке ввода или симуляции.
     */
    int run(std::string_view csvPath = "pid_result.csv");

private:
    bool readDouble(std::string_view prompt, double& value);
    bool readInt(std::string_view prompt, int& value);
    std::unique_ptr<Model> selectPlant(double& recommendedDt);
    std::unique_ptr<Model> buildLinear19();
    std::unique_ptr<Model> buildNonlinear21();
    std::unique_ptr<Model> buildOde33(double& dtOut);
    bool configurePid(PidGains& gains, double defaultDt);
    bool configureSimulation(SimulationConfig& config);
    void printSummary(const SimulationResult& result, std::string_view modelLabel);

    std::istream& in_;
    std::ostream& out_;
};
