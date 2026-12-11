#pragma once
#include <gmock/gmock.h>
#include "../src/IPlant.h"

class MockPlant : public IPlant {
public:
    MOCK_METHOD(double, update, (double u), (override));
    MOCK_METHOD(void, reset, (double start_val), (override));
    MOCK_METHOD(double, get_output, (), (const, override));
    MOCK_METHOD(std::string, get_name, (), (const, override));
};