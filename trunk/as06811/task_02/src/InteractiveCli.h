#pragma once

#include <iosfwd>
#include <memory>
#include <string>

#include "ModelBase.h"
#include "SimulationRunner.h"

class InteractiveCli {
public:
    InteractiveCli(std::istream& in, std::ostream& out);

    int execute(const std::string& csvPath = "result.csv");

private:
    bool readNumber(const std::string& prompt, double& value);
    bool readInt(const std::string& prompt, int low, int high, int& result);
    std::unique_ptr<ControlModel> promptModel();
    bool promptWaveform(WaveformKind& kind);
    bool askContinueUnstable();

    std::istream& in_;
    std::ostream& out_;
};
