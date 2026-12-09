#pragma once

#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

#include "ModelBase.h"

class ProcessDivergenceError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class WaveformKind {
    Step = 1,
    Impulse = 2,
    Harmonic = 3
};

class WaveformSource final : public InputSource {
public:
    explicit WaveformSource(WaveformKind kind, double amplitude = 1.0);

    double evaluate(int stepIndex) const override;

    WaveformKind kind() const { return kind_; }
    double amplitude() const { return amplitude_; }
    std::string csvName() const;
    std::string title() const;

private:
    WaveformKind kind_;
    double amplitude_;
};

struct StepRecord {
    int stepNumber;
    double input;
    double output;
};

class SimulationRunner {
public:
    static constexpr double kMaxFiniteOutput = 1.0e9;

    static std::vector<StepRecord> run(ControlModel& model, const InputSource& input, int steps);

    static void writeCsv(
        std::ostream& out,
        const std::vector<StepRecord>& records,
        const std::string& modelCsvName,
        const std::string& signalCsvName
    );
};
