/**
 * @file ResultWriter.cpp
 * @brief Реализация табличного вывода и экспорта в CSV.
 */
#include "ResultWriter.h"

#include <cerrno>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/types.h>
#endif
#include <fstream>
#include <iomanip>
#include <string_view>

namespace {

    void printRow(std::ostream& out, const LoopSample& s) {
        out << std::setw(6) << s.k << " |"
            << std::setw(9) << s.t << " |"
            << std::setw(10) << s.w << " |"
            << std::setw(11) << s.y << " |"
            << std::setw(11) << s.e << " |"
            << std::setw(11) << s.u << '\n';
    }

    void printLine(std::ostream& out) {
        out << std::string(71, '-') << '\n';
    }

    /// Печатает показатель или "n/a", если он не определён (отрицательное значение)
    void printOptional(std::ostream& out, double value) {
        if (value >= 0.0) {
            out << value;
        } else {
            out << "n/a";
        }
    }

} // namespace

void printTable(std::ostream& out, const std::vector<LoopSample>& samples, size_t maxRows) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << std::fixed << std::setprecision(4);

    printLine(out);
    out << std::setw(6) << "k" << " |" << std::setw(9) << "t" << " |"
        << std::setw(10) << "w" << " |" << std::setw(11) << "y" << " |"
        << std::setw(11) << "e" << " |" << std::setw(11) << "u" << '\n';
    printLine(out);

    const bool cut = maxRows > 0 && samples.size() > maxRows;
    const size_t shown = cut ? maxRows - 1 : samples.size();
    for (size_t i = 0; i < shown && i < samples.size(); ++i) {
        printRow(out, samples[i]);
    }
    if (cut) {
        out << std::setw(6) << "..." << " |" << '\n';
        printRow(out, samples.back());
    }
    printLine(out);

    out.flags(flags);
    out.precision(precision);
}

void writeCsv(std::ostream& out, const std::vector<LoopSample>& samples) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << std::setprecision(10);
    out << "k,t,w,y,e,u\n";
    for (const auto& s : samples) {
        out << s.k << ',' << s.t << ',' << s.w << ',' << s.y << ',' << s.e << ',' << s.u << '\n';
    }
    out.flags(flags);
    out.precision(precision);
}

namespace {

    /// Создаёт один каталог; true, если он создан или уже существует.
    bool makeOneDir(const std::string& dir) {
        if (dir.empty()) {
            return true;
        }
#ifdef _WIN32
        if (_mkdir(dir.c_str()) == 0) {
            return true;
        }
#else
        if (mkdir(dir.c_str(), 0750) == 0) {
            return true;
        }
#endif
        if (errno != EEXIST) {
            return false;
        }
        struct stat st {};
        return stat(dir.c_str(), &st) == 0 && (st.st_mode & S_IFDIR) != 0;
    }

    /// Создаёт все каталоги, ведущие к файлу path (аналог mkdir -p для родителя).
    bool makeParentDirs(std::string_view path) {
        const size_t last = path.find_last_of("/\\");
        if (last == std::string_view::npos || last == 0) {
            return true;
        }
        const std::string_view parent = path.substr(0, last);
        for (size_t i = 0; i <= parent.size(); ++i) {
            if (i == parent.size() || parent[i] == '/' || parent[i] == '\\') {
                const std::string part(parent.substr(0, i));
                // пропускаем пустой корень и букву диска вида "C:"
                if (part.empty() || (part.size() == 2 && part[1] == ':')) {
                    continue;
                }
                if (!makeOneDir(part)) {
                    return false;
                }
            }
        }
        return true;
    }

} // namespace

bool writeCsvFile(const std::string& path, const std::vector<LoopSample>& samples) {
    if (struct stat st {}; stat(path.c_str(), &st) == 0 && (st.st_mode & S_IFDIR) != 0) {
        return false;  // путь указывает на каталог
    }
    if (!makeParentDirs(path)) {
        return false;
    }
    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out) {
        return false;
    }
    writeCsv(out, samples);
    out.flush();
    return static_cast<bool>(out);
}

void printMetrics(std::ostream& out, const QualityMetrics& m) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << std::fixed << std::setprecision(3)
        << "overshoot = " << m.overshoot << " %, "
        << "rise time = ";
    printOptional(out, m.riseTime);
    out << ", settling time (2%) = ";
    printOptional(out, m.settlingTime);
    out << ", |e_end| = " << m.steadyError
        << ", IAE = " << m.iae
        << ", max|u| = " << m.maxControl << '\n';
    out.flags(flags);
    out.precision(precision);
}
