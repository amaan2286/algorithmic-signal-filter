# Algorithmic Signal Filter: EWMA vs. Kalman

A C++17 research-style project that compares a simple exponential moving average with a two-state Kalman filter for latent asset-price estimation during a controlled volatility shock.

The goal is not to claim a tradable alpha signal. It is to demonstrate disciplined quantitative engineering: define a data-generating process, state assumptions, implement the estimator transparently, and evaluate against known ground truth.

## What it demonstrates

- **EWMA baseline:** a responsive but memory-limited smoothing benchmark.
- **State-space model:** price and price-change states under a constant-velocity transition model.
- **Explicit matrix manipulation:** fixed-size `Vec2` / `Mat2` types implement `F P F' + Q`, Kalman gain, and the numerically safer Joseph covariance update without external libraries.
- **High-volatility regime:** the simulator raises latent process noise for steps 150–349 while retaining noisy observations.
- **Adaptive extension:** a second Kalman run maps an EWMA of squared observed returns to `Q`, allowing the state model to adapt after volatility increases.
- **Evaluation:** overall and volatile-regime RMSE/MAE measured against the simulator's unobserved latent price, with a CSV artifact for charting.

## Model

The hidden state is `x_t = [price_t, price_change_t]'` and observations contain price only:

```
x_t = F x_(t-1) + w_t,       F = [[1, 1], [0, 1]]
z_t = H x_t + v_t,           H = [1, 0]
```

`w_t` has covariance `Q`, calibrated here to the high-volatility regime; `v_t` has measurement variance `R`. The Kalman filter predicts state/covariance then updates from each observed price. The EWMA applies `s_t = alpha*z_t + (1-alpha)*s_(t-1)` with `alpha = 0.20`.

## Build and run

Requires CMake 3.20+ and a C++17 compiler.

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\signal_filter_demo.exe outputs\filter_comparison.csv
```

For single-config generators such as Ninja, the executable is usually `build/signal_filter_demo`.

If CMake is not installed, compile directly with GCC/MinGW:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src\filters.cpp src\simulation.cpp src\main.cpp -o signal_filter_demo.exe
.\signal_filter_demo.exe outputs\filter_comparison.csv
```

The executable also creates `filter_comparison.svg` beside the CSV. Open this chart in any browser; no Python packages are required.

## Read the results

The program reports RMSE and MAE against the latent (noise-free) price for EWMA, a fixed-noise Kalman filter, and an adaptive-noise Kalman filter. It also exports an SVG figure beside the CSV. The adaptive filter reacts after elevated observed-return variance; it is still an illustrative heuristic rather than a claim of optimal parameter estimation.

## Experiment notes

I used EWMA as the simple baseline because it is fast and easy to interpret, but its estimate lagged behind the simulated price when the volatility regime changed. The fixed-noise Kalman filter tracked the price more closely by estimating both the price level and its change. I then added the adaptive variant to increase the process-noise covariance after larger observed price changes. In this controlled experiment, that reduced the lag during the shock; the next step is to test whether the same behavior holds when parameters are selected in a walk-forward process on real data.

## Interview talking points

1. **Why include EWMA?** It is interpretable, cheap, and a realistic baseline. Sophisticated filters should earn their complexity through out-of-sample metrics.
2. **Why does Kalman help here?** Its velocity state distinguishes persistent movement from measurement noise; `Q` controls adaptability and `R` controls observation trust.
3. **What are the caveats?** Real prices are non-Gaussian, volatility clusters, parameters must be estimated without leakage, and filtering is not a complete trading strategy.
4. **What does “adaptive” mean?** It maps an EWMA of squared observed returns to the process-noise covariance `Q`. A production model should validate that mapping with walk-forward folds.
5. **Next extension:** add a real-data CSV reader, a held-out parameter-selection period, and a separate signal-to-position rule before reporting turnover/cost-aware trading performance.

## Resume bullet (tailor metrics after running)

> Built a C++17 state-space filtering engine using explicit 2×2 matrix operations and Joseph-form covariance updates; benchmarked a price/velocity Kalman filter against EWMA across simulated volatility regimes using RMSE and MAE.

## Layout

```
include/signal_filter/  public filters, simulation, and small matrix types
src/                    estimator and simulation implementations + CLI
tests/                  deterministic correctness checks
```
