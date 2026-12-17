#include <gtest/gtest.h>
#include "Simulation.h"
#include "InputSignal.h"
#include "DiscreteIntegrator.h"
#include <vector>
#include <cstdio>
TEST(Signals,Step) { for(int k=0;k<5;++k) EXPECT_EQ(inputSignal(1,k),1); }
TEST(Signals,Impulse) { EXPECT_EQ(inputSignal(2,0),1); EXPECT_EQ(inputSignal(2,1),0); }
TEST(Signals,Harmonic) { EXPECT_EQ(inputSignal(3,0),0); EXPECT_NEAR(inputSignal(3,1),.8414709848,1e-9); }
TEST(Signals,Unknown) { EXPECT_EQ(inputSignal(0,0),0); }
TEST(Simulation,InjectedInput) {
    DiscreteIntegrator m(.6,1); m.step(9); std::vector<int> calls;
    const std::vector<double> u{1,0,0,0};
    ASSERT_TRUE(simulate(m,[&](int k){calls.push_back(k);return u.at(k);},3,"test_output.csv"));
    EXPECT_EQ(calls,(std::vector<int>{0,1,2,3})); EXPECT_NEAR(m.output(),-.24,1e-10);
    std::ifstream in("test_output.csv"); std::string line; int count=0; while(std::getline(in,line)) ++count;
    EXPECT_EQ(count,5); in.close(); std::remove("test_output.csv");
}
TEST(Simulation,InvalidPath) { DiscreteIntegrator m(.6,1); EXPECT_FALSE(simulate(m,[](int){return 0.;},2,"missing_test_directory/out.csv")); }
TEST(Simulation,Divergence) { DiscreteIntegrator m(2,2e6); ASSERT_TRUE(simulate(m,[](int){return 1.;},5,"divergence.csv")); EXPECT_EQ(m.output(),2e6); std::remove("divergence.csv"); }
