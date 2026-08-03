#include "signal_filter/filters.hpp"
#include "signal_filter/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace {
struct Metrics { double rmse; double mae; };

Metrics evaluate(const std::vector<double>& estimate, const std::vector<signal_filter::PricePoint>& series,
                 std::size_t begin, std::size_t end) {
    double squared_error = 0.0, absolute_error = 0.0;
    for (std::size_t i = begin; i < end; ++i) {
        const double error = estimate[i] - series[i].latent_price;
        squared_error += error * error;
        absolute_error += std::abs(error);
    }
    const double n = static_cast<double>(end - begin);
    return {std::sqrt(squared_error / n), absolute_error / n};
}

void write_svg(const std::string& output_path, const std::vector<signal_filter::PricePoint>& series,
               const std::vector<double>& ewma, const std::vector<double>& kalman,
               const std::vector<double>& adaptive, const signal_filter::SimulationConfig& config) {
    std::ofstream chart(output_path);
    if (!chart) throw std::runtime_error("Could not write " + output_path);
    constexpr int width = 1200, height = 620, left = 72, right = 28, top = 48, bottom = 58;
    double minimum = series.front().latent_price, maximum = minimum;
    auto extend_range = [&](double value) { minimum = std::min(minimum, value); maximum = std::max(maximum, value); };
    for (std::size_t i = 0; i < series.size(); ++i) {
        extend_range(series[i].observed_price); extend_range(ewma[i]); extend_range(kalman[i]); extend_range(adaptive[i]);
    }
    const auto x = [&](std::size_t i) { return left + (width - left - right) * static_cast<double>(i) / (series.size() - 1); };
    const auto y = [&](double value) { return top + (height - top - bottom) * (maximum - value) / (maximum - minimum); };
    const auto path = [&](const std::vector<double>& values) {
        std::ostringstream stream;
        for (std::size_t i = 0; i < values.size(); ++i) stream << (i ? " L " : "M ") << x(i) << ' ' << y(values[i]);
        return stream.str();
    };
    std::vector<double> latent, observed;
    for (const auto& point : series) { latent.push_back(point.latent_price); observed.push_back(point.observed_price); }
    chart << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1200\" height=\"620\" viewBox=\"0 0 1200 620\">\n"
          << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/><style>text{font-family:Arial,sans-serif;fill:#1f2937}.axis{stroke:#6b7280}.grid{stroke:#e5e7eb}.line{fill:none;stroke-width:2}.small{font-size:13px}</style>\n"
          << "<text x=\"72\" y=\"28\" font-size=\"20\" font-weight=\"bold\">EWMA vs. Kalman Filtering During a Volatility Shock</text>\n"
          << "<rect x=\"" << x(config.volatile_start) << "\" y=\"" << top << "\" width=\"" << x(config.volatile_end - 1) - x(config.volatile_start) << "\" height=\"" << height - top - bottom << "\" fill=\"#fee2e2\"/>\n";
    for (int tick = 0; tick <= 5; ++tick) {
        const double value = minimum + (maximum - minimum) * tick / 5.0;
        chart << "<line class=\"grid\" x1=\"" << left << "\" x2=\"" << width - right << "\" y1=\"" << y(value) << "\" y2=\"" << y(value) << "\"/><text class=\"small\" x=\"8\" y=\"" << y(value) + 4 << "\">" << std::fixed << std::setprecision(1) << value << "</text>\n";
    }
    chart << "<line class=\"axis\" x1=\"72\" x2=\"1172\" y1=\"562\" y2=\"562\"/><line class=\"axis\" x1=\"72\" x2=\"72\" y1=\"48\" y2=\"562\"/>\n"
          << "<path class=\"line\" stroke=\"#111827\" d=\"" << path(latent) << "\"/><path fill=\"none\" stroke=\"#9ca3af\" stroke-width=\"1\" opacity=\".55\" d=\"" << path(observed) << "\"/>\n"
          << "<path class=\"line\" stroke=\"#2563eb\" d=\"" << path(ewma) << "\"/><path class=\"line\" stroke=\"#ea580c\" d=\"" << path(kalman) << "\"/><path class=\"line\" stroke=\"#059669\" d=\"" << path(adaptive) << "\"/>\n"
          << "<text class=\"small\" x=\"78\" y=\"590\">0</text><text class=\"small\" x=\"1090\" y=\"590\">Time step " << series.size() - 1 << "</text>\n"
          << "<text class=\"small\" x=\"92\" y=\"74\">black: latent price | gray: observed | blue: EWMA | orange: fixed Kalman | green: adaptive Kalman | shaded: volatile regime</text></svg>\n";
}
}

int main(int argc, char** argv) {
    const std::string output_path = argc > 1 ? argv[1] : "filter_comparison.csv";
    signal_filter::SimulationConfig config;
    const auto series = signal_filter::simulate_prices(config);

    signal_filter::EwmaFilter ewma(0.20);
    // Fixed-Q is the conventional benchmark. The adaptive version learns a
    // rolling return variance and increases Q when volatility rises.
    signal_filter::KalmanFilter kalman(series.front().observed_price, 0.0, 0.30 * 0.30, 1.10 * 1.10);
    signal_filter::KalmanFilter adaptive_kalman(series.front().observed_price, 0.0, 0.30 * 0.30, 1.10 * 1.10);
    std::vector<double> ewma_estimate, kalman_estimate, adaptive_estimate;
    ewma_estimate.reserve(series.size()); kalman_estimate.reserve(series.size()); adaptive_estimate.reserve(series.size());
    double previous_observation = series.front().observed_price;
    double return_variance = 0.30 * 0.30;
    for (const auto& point : series) {
        ewma_estimate.push_back(ewma.update(point.observed_price));
        kalman_estimate.push_back(kalman.update(point.observed_price));
        const double price_change = point.observed_price - previous_observation;
        return_variance = 0.94 * return_variance + 0.06 * price_change * price_change;
        adaptive_kalman.set_process_variance(std::max(0.01, return_variance));
        adaptive_estimate.push_back(adaptive_kalman.update(point.observed_price));
        previous_observation = point.observed_price;
    }

    std::ofstream output(output_path);
    if (!output) { std::cerr << "Could not write " << output_path << '\n'; return 1; }
    output << "step,regime,latent_price,observed_price,ewma,kalman,adaptive_kalman\n" << std::fixed << std::setprecision(6);
    for (std::size_t i = 0; i < series.size(); ++i) {
        const bool volatile_regime = i >= config.volatile_start && i < config.volatile_end;
        output << i << ',' << (volatile_regime ? "volatile" : "calm") << ',' << series[i].latent_price << ','
               << series[i].observed_price << ',' << ewma_estimate[i] << ',' << kalman_estimate[i] << ','
               << adaptive_estimate[i] << '\n';
    }
    const std::string svg_path = output_path.substr(0, output_path.find_last_of('.')) + ".svg";
    write_svg(svg_path, series, ewma_estimate, kalman_estimate, adaptive_estimate, config);

    const auto all_ewma = evaluate(ewma_estimate, series, 0, series.size());
    const auto all_kalman = evaluate(kalman_estimate, series, 0, series.size());
    const auto all_adaptive = evaluate(adaptive_estimate, series, 0, series.size());
    const auto vol_ewma = evaluate(ewma_estimate, series, config.volatile_start, config.volatile_end);
    const auto vol_kalman = evaluate(kalman_estimate, series, config.volatile_start, config.volatile_end);
    const auto vol_adaptive = evaluate(adaptive_estimate, series, config.volatile_start, config.volatile_end);
    std::cout << std::fixed << std::setprecision(4)
              << "Filter             All RMSE   All MAE   Volatile RMSE   Volatile MAE\n"
              << "EWMA               " << all_ewma.rmse << "     " << all_ewma.mae << "       " << vol_ewma.rmse << "          " << vol_ewma.mae << '\n'
              << "Kalman             " << all_kalman.rmse << "     " << all_kalman.mae << "       " << vol_kalman.rmse << "          " << vol_kalman.mae << '\n'
              << "Adaptive Kalman    " << all_adaptive.rmse << "     " << all_adaptive.mae << "       " << vol_adaptive.rmse << "          " << vol_adaptive.mae << '\n'
              << "CSV written to: " << output_path << '\n'
              << "Chart written to: " << svg_path << '\n';
}
