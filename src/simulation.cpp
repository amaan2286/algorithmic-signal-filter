#include "signal_filter/simulation.hpp"

#include <random>
#include <stdexcept>

namespace signal_filter {

std::vector<PricePoint> simulate_prices(const SimulationConfig& config) {
    if (config.steps == 0 || config.volatile_start > config.volatile_end || config.volatile_end > config.steps) {
        throw std::invalid_argument("Invalid simulation regime boundaries");
    }
    std::mt19937_64 generator(config.seed);
    std::normal_distribution<double> unit_normal(0.0, 1.0);
    std::vector<PricePoint> series;
    series.reserve(config.steps);

    double price = 100.0;
    double velocity = 0.04;
    for (std::size_t step = 0; step < config.steps; ++step) {
        const bool volatile_regime = step >= config.volatile_start && step < config.volatile_end;
        const double process_std = volatile_regime ? config.volatile_process_std : config.calm_process_std;
        velocity = 0.92 * velocity + process_std * unit_normal(generator);
        price += velocity;
        series.push_back({step, price, price + config.measurement_std * unit_normal(generator)});
    }
    return series;
}

}  // namespace signal_filter
