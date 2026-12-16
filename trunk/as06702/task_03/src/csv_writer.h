#ifndef CSV_WRITER_H
#define CSV_WRITER_H
#include "simulator.h"
#include <string>
#include <vector>
class CsvWriter {
public:
    static bool save(const std::string& filename, const std::vector<Sample>& samples);
    static void print(const std::vector<Sample>& samples);
};
#endif
