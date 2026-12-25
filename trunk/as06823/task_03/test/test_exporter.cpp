#include <gtest/gtest.h>

#include "ResultExporter.h"

#include <sstream>
#include <stdexcept>
#include <string>

/**
 * @brief Подготавливает результаты для проверки экспортера.
 */
class ResultExporterTest : public ::testing::Test {
protected:
    SimulationResult result;

    void SetUp() override {
        result.points.push_back({
            0, 0.0, 20.0, 10.0, 10.0,
            0.0, 0.0, 1.0
        });

        result.points.push_back({
            1, 0.1, 20.0, 12.0, 8.0,
            5.0, 0.0, 2.0
        });

        result.points.push_back({
            2, 0.2, 20.0, 15.0, 5.0,
            4.0, 0.5, 3.0
        });
    }
};

TEST_F(ResultExporterTest, PrintsTableHeaders) {
    std::ostringstream output;

    ResultExporter::printTable(result, output);

    const std::string text = output.str();

    EXPECT_NE(text.find("Шаг"), std::string::npos);
    EXPECT_NE(text.find("Время"), std::string::npos);
    EXPECT_NE(text.find("С регулятором"), std::string::npos);
    EXPECT_NE(text.find("Без регулятора"), std::string::npos);
    EXPECT_NE(text.find("Управление"), std::string::npos);
}

TEST_F(ResultExporterTest, PrintsAllTemperatureValues) {
    std::ostringstream output;

    ResultExporter::printTable(result, output);

    const std::string text = output.str();

    EXPECT_NE(text.find("10.0000"), std::string::npos);
    EXPECT_NE(text.find("12.0000"), std::string::npos);
    EXPECT_NE(text.find("15.0000"), std::string::npos);
}

TEST_F(ResultExporterTest, WritesCsvHeader) {
    std::ostringstream output;

    ResultExporter::writeCSV(result, output);

    const std::string text = output.str();

    EXPECT_NE(
        text.find(
            "step,time,setpoint,open_loop_temperature,"
            "temperature,error,control,disturbance"
        ),
        std::string::npos
    );
}

TEST_F(ResultExporterTest, WritesAllCsvRows) {
    std::ostringstream output;

    ResultExporter::writeCSV(result, output);

    const std::string text = output.str();

    EXPECT_NE(
        text.find("0,0.00000000,20.00000000,1.00000000"),
        std::string::npos
    );

    EXPECT_NE(
        text.find("1,0.10000000,20.00000000,2.00000000"),
        std::string::npos
    );

    EXPECT_NE(
        text.find("2,0.20000000,20.00000000,3.00000000"),
        std::string::npos
    );
}

TEST(ResultExporterValidationTest, RejectsEmptyResult) {
    SimulationResult empty;
    std::ostringstream output;

    EXPECT_THROW(
        ResultExporter::printTable(empty, output),
        std::invalid_argument
    );

    EXPECT_THROW(
        ResultExporter::writeCSV(empty, output),
        std::invalid_argument
    );
}

TEST_F(ResultExporterTest, RejectsInvalidPrecision) {
    std::ostringstream output;

    EXPECT_THROW(
        ResultExporter::printTable(result, output, 20),
        std::invalid_argument
    );
}

TEST_F(ResultExporterTest, RejectsEmptyFilename) {
    EXPECT_THROW(
        ResultExporter::exportCSV(result, ""),
        std::invalid_argument
    );
}