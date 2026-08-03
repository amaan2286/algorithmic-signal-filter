#include "signal_filter/filters.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    signal_filter::EwmaFilter ewma(0.5);
    assert(std::abs(ewma.update(10.0) - 10.0) < 1e-12);
    assert(std::abs(ewma.update(14.0) - 12.0) < 1e-12);

    // A constant observed price should be recovered rapidly by the state estimator.
    signal_filter::KalmanFilter kalman(0.0, 0.0, 0.01, 0.25);
    for (int i = 0; i < 100; ++i) kalman.update(50.0);
    assert(std::abs(kalman.state().x - 50.0) < 0.1);
    const auto covariance = kalman.covariance();
    assert(std::abs(covariance.a01 - covariance.a10) < 1e-12);
    assert(covariance.a00 >= 0.0 && covariance.a11 >= 0.0);
    std::cout << "All filter tests passed.\n";
}
