#include <gtest/gtest.h>
#include "DiscreteIntegrator.h"
#include "LogisticModel.h"
#include "InputDriveModel.h"
#include <vector>
#include <string>
struct LinearCase { double a,b; std::vector<double> u,y; };
class LinearSteps : public testing::TestWithParam<LinearCase> {};
static std::string LinearCaseName(const testing::TestParamInfo<LinearCase>& info) {
    static const char* names[] = {
        "DefaultStepInput", "ImpulseThenZero", "ZeroCoefficient",
        "NegativeCoefficient", "ZeroInput", "UnstableCoefficient"
    };
    return names[info.index];
}
TEST_P(LinearSteps, KnownValues) {
    const auto& c=GetParam(); DiscreteIntegrator m(c.a,c.b);
    for(size_t k=0;k<c.u.size();++k) EXPECT_NEAR(m.step(c.u[k]),c.y[k],1e-10);
}
INSTANTIATE_TEST_SUITE_P(Inputs,LinearSteps,testing::Values(
    LinearCase{.6,1,{1,1,1},{1,.6,.36}},
    LinearCase{.6,1,{1,0,0},{1,-.4,-.24}},
    LinearCase{0,2,{1,2,2},{2,2,0}},
    LinearCase{-.5,1,{1,1,1},{1,-.5,.25}},
    LinearCase{.6,1,{0,0,0},{0,0,0}},
    LinearCase{1.2,1,{1,1,1},{1,1.2,1.44}}), LinearCaseName);
struct NonlinearCase { double a,b,c; std::vector<double> u,y; };
class LogisticSteps : public testing::TestWithParam<NonlinearCase> {};
static std::string LogisticCaseName(const testing::TestParamInfo<NonlinearCase>& info) {
    static const char* names[] = {
        "DefaultParameters", "ConstantPositiveInput", "ZeroInput",
        "LinearLimit", "ZeroNonlinearCoefficient"
    };
    return names[info.index];
}
TEST_P(LogisticSteps, KnownValues) {
    const auto& c=GetParam(); LogisticModel m(c.a,c.b,c.c);
    for(size_t k=0;k<c.u.size();++k) EXPECT_NEAR(m.step(c.u[k]),c.y[k],1e-9);
}
INSTANTIATE_TEST_SUITE_P(Inputs,LogisticSteps,testing::Values(
    NonlinearCase{2.5,.3,.2,{1,0,0},{.3,.525,.6234375}},
    NonlinearCase{2.5,.3,.2,{1,1,1},{.3,.825,.6609375+.2*std::sin(.3)}},
    NonlinearCase{2.5,.3,.2,{0,0},{0,0}},
    NonlinearCase{2.5,1,0,{1,0},{1,0}},
    NonlinearCase{0,1,0,{-1,2},{-1,2}}), LogisticCaseName);
struct EulerCase { double b,dt,u; int n; };
class EulerSteps : public testing::TestWithParam<EulerCase> {};
static std::string EulerCaseName(const testing::TestParamInfo<EulerCase>& info) {
    static const char* names[] = {
        "StandardStep", "SmallStep", "NegativeInput",
        "ZeroCoefficient", "ZeroInput"
    };
    return names[info.index];
}
TEST_P(EulerSteps, MatchesExactConstantInput) {
    auto c=GetParam(); InputDriveModel m(c.b,c.dt);
    for(int k=1;k<=c.n;++k) EXPECT_NEAR(m.step(c.u),k*c.dt*c.b*c.u,1e-10);
}
INSTANTIATE_TEST_SUITE_P(Inputs,EulerSteps,testing::Values(
    EulerCase{.5,.1,1,20},EulerCase{.5,.01,1,200},EulerCase{.5,.1,-2,10},
    EulerCase{0,.1,1,10},EulerCase{.5,.1,0,10}), EulerCaseName);
TEST(Reset,Linear) { DiscreteIntegrator m(.6,1); m.step(1); m.reset(); EXPECT_EQ(m.output(),0); EXPECT_EQ(m.step(1),1); EXPECT_FALSE(m.name().empty()); }
TEST(Reset,Logistic) { LogisticModel m(2.5,.3,.2); m.step(1); m.step(1); m.reset(); EXPECT_EQ(m.output(),0); EXPECT_DOUBLE_EQ(m.step(1),.3); EXPECT_FALSE(m.name().empty()); }
TEST(Reset,Euler) { InputDriveModel m(.5,.1); m.step(1); m.reset(); EXPECT_EQ(m.output(),0); EXPECT_DOUBLE_EQ(m.step(1),.05); EXPECT_FALSE(m.name().empty()); }
