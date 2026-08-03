#pragma once

#include <cstdint>
#include <vector>

namespace signal_filter {

struct PricePoint {
    std::size_t step;
    double latent_price;
    double observed_price;
};

struct SimulationConfig {
    std::size_t steps{500};
    std::uint64_t seed{2027};
    double calm_process_std{0.30};
    double volatile_process_std{1.80};
    double measurement_std{1.10};
    std::size_t volatile_start{150};
    std::size_t volatile_end{350};
};

std::vector<PricePoint> simulate_prices(const SimulationConfig& config);

}  // namespace signal_filter
