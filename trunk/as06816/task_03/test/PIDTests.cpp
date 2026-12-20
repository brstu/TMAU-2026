#include <gtest/gtest.h>
#include <limits>
#include "PIDController.h"

TEST(PID, PureProportional) {
    PIDController pid({2.,0.,0.,-100.,100.});
    EXPECT_DOUBLE_EQ(pid.update(3.,1.), 6.);
    EXPECT_DOUBLE_EQ(pid.update(-2.,0.5), -4.);
}

TEST(PID, IntegralAccumulatesWithTimeStep) {
    PIDController pid({0.,2.,0.,-100.,100.});
    EXPECT_DOUBLE_EQ(pid.update(3.,0.5), 3.);
    EXPECT_DOUBLE_EQ(pid.update(2.,0.5), 5.);
    EXPECT_DOUBLE_EQ(pid.integral(), 5.);
}

TEST(PID, DerivativeUsesDifferenceDividedByDt) {
    PIDController pid({0.,0.,2.,-100.,100.});
    EXPECT_DOUBLE_EQ(pid.update(4.,0.5),0.);
    EXPECT_DOUBLE_EQ(pid.update(5.,0.5),4.);
    EXPECT_DOUBLE_EQ(pid.update(3.,0.5),-8.);
}

TEST(PID, FullPositionFormula) {
    PIDController pid({2.,1.,0.5,-100.,100.});
    EXPECT_DOUBLE_EQ(pid.update(4.,0.5),10.);
    // P=6, I=3.5, D=-1.0.
    EXPECT_DOUBLE_EQ(pid.update(3.,0.5),8.5);
}

TEST(PID, UpperSaturationAndAntiWindup) {
    PIDController pid({10.,1.,0.,-2.,2.});
    for (int i=0;i<50;++i) EXPECT_DOUBLE_EQ(pid.update(10.,1.),2.);
    EXPECT_DOUBLE_EQ(pid.integral(),0.);
    EXPECT_DOUBLE_EQ(pid.update(0.,1.),0.);
}

TEST(PID, LowerSaturationAndAntiWindup) {
    PIDController pid({10.,1.,0.,-2.,2.});
    for (int i=0;i<50;++i) EXPECT_DOUBLE_EQ(pid.update(-10.,1.),-2.);
    EXPECT_DOUBLE_EQ(pid.integral(),0.);
}

TEST(PID, IntegralCanUnwindWhenOutputSaturated) {
    PIDController pid({0.,1.,0.,-5.,5.});
    EXPECT_DOUBLE_EQ(pid.update(10.,1.),5.);
    EXPECT_DOUBLE_EQ(pid.integral(),5.);
    EXPECT_DOUBLE_EQ(pid.update(10.,1.),5.);
    EXPECT_DOUBLE_EQ(pid.integral(),5.);
    EXPECT_DOUBLE_EQ(pid.update(-1.,1.),4.);
    EXPECT_DOUBLE_EQ(pid.integral(),4.);
}

TEST(PID, PureIntegralCanReachNegativeActuatorLimit) {
    PIDController pid({0.,1.,0.,-5.,5.});
    EXPECT_DOUBLE_EQ(pid.update(-10.,1.),-5.);
    EXPECT_DOUBLE_EQ(pid.integral(),-5.);
    EXPECT_DOUBLE_EQ(pid.update(1.,1.),-4.);
}

TEST(PID, ResetClearsHistory) {
    PIDController pid({1.,1.,1.,-100.,100.});
    pid.update(4.,1.);
    pid.update(5.,1.);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.integral(),0.);
    EXPECT_DOUBLE_EQ(pid.update(1.,1.),2.);
}

TEST(PID, RejectsNonPositiveTimeStep) {
    PIDController pid;
    EXPECT_THROW(pid.update(1.,0.),std::invalid_argument);
    EXPECT_THROW(pid.update(1.,-1.),std::invalid_argument);
}

TEST(PID, RejectsInvalidCoefficientsAndLimits) {
    EXPECT_THROW((PIDController({-1.,0.,0.,-1.,1.})),std::invalid_argument);
    EXPECT_THROW((PIDController({1.,0.,0.,2.,1.})),std::invalid_argument);
}

TEST(PID, RejectsNonFiniteValues) {
    PIDController pid;
    const double nan=std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(pid.update(nan,1.),std::invalid_argument);
    EXPECT_THROW((PIDController({nan,0.,0.,-1.,1.})),std::invalid_argument);
}

TEST(PID, OverflowDetected) {
    PIDController pid({1e308,0.,0.,-1.,1.});
    EXPECT_THROW(pid.update(10.,1.),std::overflow_error);
}
