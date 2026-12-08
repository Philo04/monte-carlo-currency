#include <benchmark/benchmark.h>
#include <omp.h>
#include <vector>
#include "monte_carlo.h"

static void BM_Deprecated_Simulate(benchmark::State& state) {
    for (auto _ : state) {
        auto res = simulate(100.0, 0.05, 0.2, 1.0, 252, 10000);
        benchmark::DoNotOptimize(res);
    }
}
BENCHMARK(BM_Deprecated_Simulate);

static void BM_NewSimulator_SingleThread(benchmark::State& state) {
    omp_set_num_threads(1);
    MonteCarloCorrelatedSimulator sim(1.0, 252, state.range(0));
    std::vector<double> S0 = {100.0}, mu = {0.05}, sigma = {0.2}, corr = {1.0};

    for (auto _ : state) {
        sim.simulate(S0, mu, sigma, corr);
        auto res = sim.option_prices({100.0}, 0.05);
        benchmark::DoNotOptimize(res);
    }
}
BENCHMARK(BM_NewSimulator_SingleThread)->Arg(100000)->Unit(benchmark::kMillisecond);

static void BM_NewSimulator_MultiThread(benchmark::State& state) {
    omp_set_num_threads(4);
    MonteCarloCorrelatedSimulator sim(1.0, 252, state.range(0));
    std::vector<double> S0 = {100.0}, mu = {0.05}, sigma = {0.2}, corr = {1.0};

    for (auto _ : state) {
        sim.simulate(S0, mu, sigma, corr);
        auto res = sim.option_prices({100.0}, 0.05);
        benchmark::DoNotOptimize(res);
    }
}
BENCHMARK(BM_NewSimulator_MultiThread)->Arg(100000)->Unit(benchmark::kMillisecond);

static void BM_MultiAsset_Correlated(benchmark::State& state) {
    omp_set_num_threads(4);
    MonteCarloCorrelatedSimulator sim(1.0, 252, state.range(0));
    
    std::vector<double> S0 = {1.1, 1.2, 140.0};
    std::vector<double> mu = {0.01, 0.02, -0.01};
    std::vector<double> sigma = {0.1, 0.15, 0.08};
    std::vector<double> corr = {
        1.0,  0.6, -0.2,
        0.6,  1.0, -0.1,
       -0.2, -0.1,  1.0
    };

    for (auto _ : state) {
        sim.simulate(S0, mu, sigma, corr);
        auto res = sim.option_prices({1.12, 1.30, 140.0}, 0.05);
        benchmark::DoNotOptimize(res);
    }
}
BENCHMARK(BM_MultiAsset_Correlated)->Arg(100000)->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();