#pragma once

#include "Simulation.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <string>

/**
 * @brief Ошибка экспорта результатов.
 */
class ResultExportError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Вывод и сохранение результатов симуляции.
 */
class ResultExporter final {
public:
    /**
     * @brief Выводит результаты в табличном виде.
     */
    static void printTable(
        const SimulationResult& result,
        std::ostream& output,
        int precision = 4
    ) {
        validate(result, precision);

        const auto oldFlags = output.flags();
        const auto oldPrecision = output.precision();

        output << std::fixed << std::setprecision(precision);

        output
            << '\n'
            << "============================================================================================\n"
            << std::left
            << std::setw(7)  << "Шаг"
            << std::setw(11) << "Время"
            << std::setw(13) << "Задание"
            << std::setw(17) << "Без регулятора"
            << std::setw(17) << "С регулятором"
            << std::setw(13) << "Ошибка"
            << std::setw(13) << "Управление"
            << std::setw(13) << "Возмущение"
            << '\n'
            << "--------------------------------------------------------------------------------------------\n";

        for (const auto& point : result.points) {
            output
                << std::left
                << std::setw(7)  << point.step
                << std::setw(11) << point.time
                << std::setw(13) << point.setpoint
                << std::setw(17) << point.openLoopTemperature
                << std::setw(17) << point.temperature
                << std::setw(13) << point.error
                << std::setw(13) << point.control
                << std::setw(13) << point.disturbance
                << '\n';
        }

        output
            << "============================================================================================\n";

        output.flags(oldFlags);
        output.precision(oldPrecision);

        if (!output) {
            throw ResultExportError(
                "Не удалось вывести таблицу."
            );
        }
    }

    /**
     * @brief Записывает данные в CSV-поток.
     */
    static void writeCSV(
        const SimulationResult& result,
        std::ostream& output,
        int precision = 8
    ) {
        validate(result, precision);

        output
            << "step,time,setpoint,open_loop_temperature,"
               "temperature,error,control,disturbance\n";

        output << std::fixed << std::setprecision(precision);

        for (const auto& point : result.points) {
            output
                << point.step << ','
                << point.time << ','
                << point.setpoint << ','
                << point.openLoopTemperature << ','
                << point.temperature << ','
                << point.error << ','
                << point.control << ','
                << point.disturbance << '\n';
        }

        if (!output) {
            throw ResultExportError(
                "Ошибка записи CSV."
            );
        }
    }

    /**
     * @brief Экспортирует симуляцию в CSV-файл.
     */
    static void exportCSV(
        const SimulationResult& result,
        const std::filesystem::path& filename,
        int precision = 8
    ) {
        if (filename.empty()) {
            throw std::invalid_argument(
                "Имя CSV-файла не задано."
            );
        }

        validate(result, precision);

        std::filesystem::create_directories(
            filename.parent_path()
        );

        std::ofstream file(filename);

        if (!file.is_open()) {
            throw ResultExportError(
                "Не удалось открыть CSV-файл."
            );
        }

        writeCSV(result, file, precision);

        file.close();

        if (file.fail()) {
            throw ResultExportError(
                "Не удалось сохранить CSV-файл."
            );
        }
    }

private:
    static void validate(
        const SimulationResult& result,
        int precision
    ) {
        if (result.points.empty()) {
            throw std::invalid_argument(
                "Нет данных для экспорта."
            );
        }

        if (precision < 0 || precision > 15) {
            throw std::invalid_argument(
                "Точность должна быть от 0 до 15."
            );
        }
    }
};