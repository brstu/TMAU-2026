#pragma once
#include <functional>
#include <utility>

class InputProvider {
public:
    virtual ~InputProvider() = default;
    virtual double valueAt(int step) = 0;
};

class FunctionInputProvider final : public InputProvider {
    std::function<double(int)> function_;
public:
    explicit FunctionInputProvider(std::function<double(int)> function)
        : function_(std::move(function)) {}
    double valueAt(int step) override { return function_(step); }
};
