#pragma once

#include <iosfwd>
#include <memory>
#include <string>

#include "Model.h"
#include "SignalGenerator.h"

class ConsoleApp {
private:
    std::istream& in_;
    std::ostream& out_;

    bool readDouble(const std::string& prompt, double& value);
    bool readInt(const std::string& prompt, int& value);
    std::unique_ptr<Model> configureModel19();
    std::unique_ptr<Model> configureModel21();
    std::unique_ptr<Model> configureModel33();
    std::unique_ptr<Model> configureModel11();
    std::unique_ptr<Model> configureModel22();
    std::unique_ptr<Model> configureModel23();
    std::unique_ptr<Model> selectAndConfigureModel();
    bool selectSignal(SignalType& type, double& amplitude);
    bool confirmUnstableRun();

public:
    ConsoleApp(std::istream& in, std::ostream& out);

    int run(const std::string& csvPath = "result.csv");
};
