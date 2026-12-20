#pragma once
#include <gmock/gmock.h>
#include <string>
#include "../src/IPlant.h"

class MockPlant : public IPlant {
public:
    MOCK_METHOD(void, reset, (), (override));
    MOCK_METHOD(double, update, (double control, double disturbance), (override));
    MOCK_METHOD(double, get_output, (), (const, override));
    MOCK_METHOD(std::string, get_name, (), (const, override));
};