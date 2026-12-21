#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "results.hpp"

namespace {

std::vector<Sample> sampleRows() {
    return {{0, 0.0, 10.0, 0.0, 0.0, 10.0}, {1, 0.5, 10.0, 2.0, 1.5, 8.5}};
}

}  // namespace


TEST(Results, CsvHasHeaderAndOneLinePerSample) {
    std::ostringstream out;

    writeCsv(out, "Model 1.6", sampleRows());

    EXPECT_EQ(out.str(),
              "model,tau,t,g,u,y,e\n"
              "Model 1.6,0,0.000000,10.000000,0.000000,0.000000,10.000000\n"
              "Model 1.6,1,0.500000,10.000000,2.000000,1.500000,8.500000\n");
}

TEST(Results, TableContainsHeaderAndValues) {
    std::ostringstream out;

    printTable(out, "Model 2.10", sampleRows());

    const std::string text = out.str();
    for (const char* column : {"tau", "t", "g", "u", "y", "e"}) {
        EXPECT_NE(text.find(column), std::string::npos) << column;
    }
    EXPECT_NE(text.find("Model 2.10"), std::string::npos);
    EXPECT_NE(text.find("1.500000"), std::string::npos);
}

TEST(Results, TablePreservesStreamFormatting) {
    std::ostringstream out;
    out.precision(3);
    const auto flags = out.flags();

    printTable(out, "Model 1.6", sampleRows());

    EXPECT_EQ(out.precision(), 3);
    EXPECT_EQ(out.flags(), flags);
}

TEST(Results, SaveCsvCreatesDirectoryAndFile) {
    const auto dir = std::filesystem::temp_directory_path() / "task03_results" / "nested";
    const auto file = dir / "results.csv";
    std::error_code ignored;
    std::filesystem::remove_all(dir.parent_path(), ignored);

    EXPECT_TRUE(saveCsv(file, "Model 1.6", sampleRows()));

    std::string header;
    {
        std::ifstream in(file);
        std::getline(in, header);
    }   // the file must be closed before deletion (Windows)
    EXPECT_EQ(header, "model,tau,t,g,u,y,e");
    std::filesystem::remove_all(dir.parent_path(), ignored);
}

TEST(Results, SaveCsvFailsForUnwritablePath) {
    const auto blocker = std::filesystem::temp_directory_path() / "task03_blocker";
    std::ofstream(blocker) << "file";

    EXPECT_FALSE(saveCsv(blocker / "results.csv", "Model 1.6", sampleRows()));
    std::error_code ignored;
    std::filesystem::remove(blocker, ignored);
}

TEST(Results, PlotFailsForMissingScript) {
    EXPECT_FALSE(plotResults("no_such_script.py", "no_such_file.csv"));
}
