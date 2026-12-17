#pragma once

#include <memory>
#include <string>

#include "InputType.h"
#include "model.h"

class ConsoleUI
{
public:
    explicit ConsoleUI(bool enablePlot = true);

    void run();

private:
    bool enablePlot;

    int readSteps() const;
    InputType selectImpact() const;
    std::unique_ptr<Model> selectModel(std::string& name);
    double readDouble(const std::string& prompt) const;
    int readChoice(int min, int max) const;
};
