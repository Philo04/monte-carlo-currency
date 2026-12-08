#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <cmath>
#include <chrono>
#include <vector>
#include "monte_carlo.h"

TEST_CASE("Monte Carlo Simulation basic test", "[simulate][deprecated]") {
	double s0 = 100.0;
	double mu = 0.05;
	double sigma = 0.2;
	double time = 1.0;
	int steps = 252;
	int simulations = 1000;

	auto results = simulate(s0, mu, sigma, time, steps, simulations);
	REQUIRE(results.size() == simulations);
	
	for (double price : results) {
		REQUIRE(price > 0.0);
	}
}

TEST_CASE("Multi-asset basic simulation test", "[simulate][multi_asset]") {
	double time = 1.0;
	int steps = 252;
	int simulations = 1000;
	MonteCarloCorrelatedSimulator sim(time, steps, simulations);
	
	std::vector<double> s0 = {1.10, 1.25};
	std::vector<double> mu = {0.0, 0.0};
	std::vector<double> sigma = {0.1, 0.1};
	std::vector<double> corr = {
		1.0, 0.0,
		0.0, 1.0
	};

	MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr);
	REQUIRE(status == MonteCarloStatus::success);

	auto prices = sim.option_prices({1.11, 1.26}, 0.05);
	REQUIRE(prices.has_value());
	REQUIRE(prices->first.size() == 2);  // 2 Call опциона
	REQUIRE(prices->second.size() == 2); // 2 Put опциона
}

TEST_CASE("Zero volatility deterministic test", "[simulate]") {
	double time = 1.0;
	int steps = 25;
	int simulations = 100;
	MonteCarloCorrelatedSimulator sim(time, steps, simulations);
	
	std::vector<double> s0 = {1., 2.};
	std::vector<double> mu = {0.1, 0.05};
	std::vector<double> sigma = {0, 0};
	std::vector<double> corr = {
		1.0, 0.0,
		0.0, 1.0
	};
	std::vector<double> strikes = {1.5, 1.75};
	double risk_free_rate = 0.05;

	MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr);
	REQUIRE(status == MonteCarloStatus::success);

	auto prices = sim.option_prices(strikes, risk_free_rate);
	// При нулевой волатильности цена должна расти строго по формуле
	for(int i = 0;i < s0.size();i++){
		double expected_S = s0[i] * std::exp(mu[i] * time);
		double expected_call = std::max(expected_S - strikes[i], 0.) * std::exp(-risk_free_rate * time);
		double expected_put = std::max(strikes[i] - expected_S, 0.) * std::exp(-risk_free_rate * time);
		REQUIRE(prices->first[i] == Catch::Approx(expected_call).epsilon(0.001));
		REQUIRE(prices->second[i] == Catch::Approx(expected_put).epsilon(0.001));
	}
}

TEST_CASE("Perfect correlation test", "[simulate][correlation]") {
	MonteCarloCorrelatedSimulator sim(1.0, 252, 50000);
	
	std::vector<double> s0 = {100.0, 100.0};
	std::vector<double> mu = {0.1, 0.1};
	std::vector<double> sigma = {0.2, 0.2};
	std::vector<double> corr = {
		1.0, 0.99999999,
		0.99999999, 1.0
	};// При корреляции ~1.0 активы должны вести себя одинаково

	MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr);
	REQUIRE(status == MonteCarloStatus::success);
	auto prices = sim.option_prices({100.0, 100.0}, 0.05);

	REQUIRE(prices.has_value());
	REQUIRE(prices->first[0] == Catch::Approx(prices->first[1]).margin(1e-5));
	REQUIRE(prices->second[0] == Catch::Approx(prices->second[1]).margin(1e-5));
}

TEST_CASE("Option pricing vs Black-Scholes", "[option_prices]") {
	double S = 100.0, K = 100.0, T = 1.0, r = 0.05, sigma = 0.2;
	
	MonteCarloCorrelatedSimulator sim(T, 252, 1000000);
	
	std::vector<double> s0 = {S};
	std::vector<double> mu = {r}; // В риск-нейтральном мире дрифт = безрисковой ставке
	std::vector<double> vol = {sigma};
	std::vector<double> corr = {1.0};

	MonteCarloStatus status = sim.simulate(s0, mu, vol, corr);
	REQUIRE(status == MonteCarloStatus::success);
	auto prices = sim.option_prices({K}, r);

	REQUIRE(prices.has_value());
	
	// Аналитическая цена Call по Блэку-Шоулзу
	double d1 = (std::log(S / K) + (r + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
	double d2 = d1 - sigma * std::sqrt(T);
	double analytical_call = S * 0.5 * std::erfc(-d1 / std::sqrt(2.)) - K * std::exp(-r * T) * 0.5 * std::erfc(-d2 / std::sqrt(2.));
	
	// Допустимая погрешность из-за случайности Монте-Карло
	REQUIRE(prices->first[0] == Catch::Approx(analytical_call).margin(0.1));
}

TEST_CASE("Invalid correlation matrix", "[simulate][correlation]") {
	MonteCarloCorrelatedSimulator sim(1.0, 10, 100);
	
	std::vector<double> s0 = {100.0, 100.0};
	std::vector<double> mu = {0.0, 0.0};
	std::vector<double> sigma = {0.1, 0.1};
	std::vector<double> corr = {
		1.0, 1.5,
		1.5, 1.0
	}; 

	MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr);
	REQUIRE(status == MonteCarloStatus::non_positive_matrix);
}

TEST_CASE("Vector size mismatch", "[simulate][errors]") {
	MonteCarloCorrelatedSimulator sim(1.0, 252, 1000);
	
	std::vector<double> s0 = {100.0, 100.0};
	std::vector<double> mu = {0.05}; // Ошибка: размер 1, а должен быть 2
	std::vector<double> sigma = {0.2, 0.2};
	std::vector<double> corr = {
		1.0, 0.0,
		0.0, 1.0
	};

	MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr);
	REQUIRE(status == MonteCarloStatus::vector_size_mismatch);

	// Проверка, что option_prices вернет nullopt при неверном размере страйков
	sim.simulate({100.0}, {0.05}, {0.2}, {1.0});
	auto prices = sim.option_prices({100.0, 100.0}, 0.05); // Передано 2 страйка для 1 актива
	REQUIRE(!prices.has_value());
}

// Проверка производительности (не более 1 секунды для 100к путей)
TEST_CASE("Performance requirement (NFR-1)", "[performance]") {
	MonteCarloCorrelatedSimulator sim(1.0, 252, 100000);
	std::vector<double> s0 = {100.0};
	std::vector<double> mu = {0.05};
	std::vector<double> sigma = {0.2};
	std::vector<double> corr = {1.0};

	auto start = std::chrono::high_resolution_clock::now();
	sim.simulate(s0, mu, sigma, corr);
	sim.option_prices({100.0}, 0.05);
	auto end = std::chrono::high_resolution_clock::now();
	
	std::chrono::duration<double> elapsed = end - start;
	REQUIRE(elapsed.count() < 1.0);
}
