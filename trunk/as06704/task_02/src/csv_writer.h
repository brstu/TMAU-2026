#ifndef TIMAY_TASK02_CSV_WRITER_H
#define TIMAY_TASK02_CSV_WRITER_H

#include "simulator.h"

#include <string>
#include <vector>

class CsvWriter {
public:
    static bool save(const std::string& filename,
                     const std::vector<Sample>& rows,
                     const std::string& modelLabel,
                     const std::string& signalLabel);
    static void printTable(const std::vector<Sample>& rows);
};

#endif
