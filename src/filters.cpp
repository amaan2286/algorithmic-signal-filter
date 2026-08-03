#include "signal_filter/filters.hpp"

#include <stdexcept>

namespace signal_filter {

EwmaFilter::EwmaFilter(double alpha) : alpha_(alpha) {
    if (alpha <= 0.0 || alpha > 1.0) throw std::invalid_argument("EWMA alpha must be in (0, 1]");
}

double EwmaFilter::update(double observation) {
    if (!initialized_) {
        estimate_ = observation;
        initialized_ = true;
    } else {
        estimate_ = alpha_ * observation + (1.0 - alpha_) * estimate_;
    }
    return estimate_;
}

KalmanFilter::KalmanFilter(double initial_price, double initial_velocity, double process_variance,
                           double measurement_variance)
    : transition_{1.0, 1.0, 0.0, 1.0},
      // Constant-velocity white-noise acceleration model, dt = 1.
      process_noise_{0.25 * process_variance, 0.5 * process_variance,
                     0.5 * process_variance, process_variance},
      measurement_variance_(measurement_variance),
      state_{initial_price, initial_velocity},
      covariance_{25.0, 0.0, 0.0, 9.0} {
    if (process_variance < 0.0 || measurement_variance <= 0.0) {
        throw std::invalid_argument("Invalid Kalman noise variance");
    }
}

void KalmanFilter::set_process_variance(double process_variance) {
    if (process_variance < 0.0) throw std::invalid_argument("Process variance cannot be negative");
    process_noise_ = {0.25 * process_variance, 0.5 * process_variance,
                      0.5 * process_variance, process_variance};
}

double KalmanFilter::update(double observed_price) {
    // Predict: x- = F x, P- = F P F' + Q.
    state_ = transition_ * state_;
    covariance_ = symmetrize(transition_ * covariance_ * transition_.transpose() + process_noise_);

    // H = [1, 0]. Innovation covariance is the scalar S = H P- H' + R.
    const double innovation = observed_price - state_.x;
    const double innovation_variance = covariance_.a00 + measurement_variance_;
    const Vec2 gain{covariance_.a00 / innovation_variance, covariance_.a10 / innovation_variance};
    state_ = state_ + gain * innovation;

    // Joseph covariance update preserves symmetry and positive semidefiniteness.
    const Mat2 i_minus_kh{1.0 - gain.x, 0.0, -gain.y, 1.0};
    covariance_ = symmetrize(i_minus_kh * covariance_ * i_minus_kh.transpose() + outer(gain, gain) * measurement_variance_);
    return state_.x;
}

}  // namespace signal_filter
