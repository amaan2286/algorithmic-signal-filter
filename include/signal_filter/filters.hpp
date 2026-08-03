#pragma once

#include "signal_filter/matrix2.hpp"

namespace signal_filter {

class EwmaFilter {
public:
    explicit EwmaFilter(double alpha);
    double update(double observation);
    double estimate() const { return estimate_; }

private:
    double alpha_;
    bool initialized_{false};
    double estimate_{0.0};
};

class KalmanFilter {
public:
    // State is [price, price_change]. Observation measures price only.
    KalmanFilter(double initial_price, double initial_velocity, double process_variance,
                 double measurement_variance);
    // Update Q between observations. Used by the adaptive-volatility experiment.
    void set_process_variance(double process_variance);
    double update(double observed_price);
    Vec2 state() const { return state_; }
    Mat2 covariance() const { return covariance_; }

private:
    Mat2 transition_;
    Mat2 process_noise_;
    double measurement_variance_;
    Vec2 state_;
    Mat2 covariance_;
};

}  // namespace signal_filter
