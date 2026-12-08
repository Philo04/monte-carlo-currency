#include <cmath>
#include <random>
#include <algorithm>
#include "monte_carlo.h"

[[deprecated]] std::vector<double> simulate(double s0, double mu, double sigma, double time, int steps, int simulations){
	std::vector<double> final_prices;
	final_prices.reserve(simulations);

	std::random_device rd;
	std::mt19937 gen(rd());
	std::normal_distribution<> d(0, 1.);

	double dt = time / steps;

	for (int i = 0; i < simulations; ++i) {
		double price = s0;
		for (int j = 0; j < steps; ++j) {
			double z = d(gen);
			price *= std::exp((mu - 0.5 * sigma * sigma) * dt + sigma * std::sqrt(dt) * z);// Формула GBM
		}
		final_prices.push_back(price);
	}

	return final_prices;
}

bool MonteCarloCorrelatedSimulator::compute_cholesky(const std::vector<double>& corr_matrix) {
	cholesky_matrix.assign(num_assets * num_assets, 0);
	for (int i = 0; i < num_assets; i++) {
		for (int j = 0; j <= i; j++) {
			double sum = 0;
			for (int k = 0; k < j; k++) {
				sum += cholesky_matrix[i * num_assets + k] * cholesky_matrix[j * num_assets + k];
			}
			if (i == j) {
				double val = corr_matrix[i * num_assets + i] - sum;
				if (val <= 0) {
					return false;
				}
				cholesky_matrix[i * num_assets + i] = std::sqrt(val);
			} else {
				cholesky_matrix[i * num_assets + j] = (corr_matrix[i * num_assets + j] - sum) / cholesky_matrix[j * num_assets + j];
			}
		}
	}
	return true;
}

MonteCarloStatus MonteCarloCorrelatedSimulator::simulate(
	const std::vector<double>& initial_prices,
	const std::vector<double>& drifts,
	const std::vector<double>& volatilities,
	const std::vector<double>& corr_matrix
){
	num_assets = initial_prices.size();
	if (initial_prices.size() != num_assets || drifts.size() != num_assets || volatilities.size() != num_assets || corr_matrix.size() != num_assets * num_assets){
		return MonteCarloStatus::vector_size_mismatch;
	}
	s0 = initial_prices;
	mu = drifts;
	sigma = volatilities;
	
	if (!compute_cholesky(corr_matrix)){
		return MonteCarloStatus::non_positive_matrix;
	}
	
	S.resize(simulations * num_assets);

	double dt = time / steps;
	double sqrt_dt = std::sqrt(dt);
	
	#pragma omp parallel
	{
		std::random_device rd;
		std::mt19937 gen(rd());
		std::normal_distribution<> d(0, 1.);// генераторы случайных чисел не потокобезопасны, поэтому для каждого потока свой объект

		std::vector<double> Z_independent(num_assets);
		std::vector<double> Z_correlated(num_assets);
		std::vector<double> S_current(num_assets);

		#pragma omp for
		for (int path = 0; path < simulations; path++) {
			S_current = s0;
			for (int step = 0; step < steps; step++) {
				for (int i = 0; i < num_assets; i++) {
					Z_independent[i] = d(gen);
				}
				for (int i = 0; i < num_assets; i++) {
					Z_correlated[i] = 0;
					for (int j = 0; j <= i; ++j) {
						Z_correlated[i] += cholesky_matrix[i * num_assets + j] * Z_independent[j];
					}
				}
				for (int i = 0; i < num_assets; i++) {
					S_current[i] *= std::exp((mu[i] - 0.5 * sigma[i] * sigma[i]) * dt + sigma[i] * sqrt_dt * Z_correlated[i]);
				}
			}
			for (int i = 0; i < num_assets; i++) {
				S[path * num_assets + i] = S_current[i];
			}
		}
	}
	return MonteCarloStatus::success;
}

std::optional<std::pair<std::vector<double>, std::vector<double>>> MonteCarloCorrelatedSimulator::option_prices(const std::vector<double>& strikes, double risk_free_rate) const {
	if (strikes.size() != num_assets || S.size() != static_cast<size_t>(simulations) * num_assets){
		return std::nullopt;
	}
	std::vector<double> call_prices(num_assets, 0);
	std::vector<double> put_prices(num_assets, 0);
	
	#pragma omp parallel
	{
		std::vector<double> local_call_payoffs(num_assets, 0);
		std::vector<double> local_put_payoffs(num_assets, 0);
		#pragma omp for
		for (int path = 0; path < simulations; path++) {
			for (int i = 0; i < num_assets; i++) {
				local_call_payoffs[i] += std::max(S[path * num_assets + i] - strikes[i], 0.);
				local_put_payoffs[i] += std::max(strikes[i] - S[path * num_assets + i], 0.);
			}
		}
		
		#pragma omp critical
		{
			for (int i = 0; i < num_assets; i++) {
				call_prices[i] += local_call_payoffs[i];
				put_prices[i] += local_put_payoffs[i];
			}
		}
	}
	
	for (int i = 0; i < num_assets; i++) {
		call_prices[i] = (call_prices[i] / simulations) * std::exp(-risk_free_rate * time);
		put_prices[i] = (put_prices[i] / simulations) * std::exp(-risk_free_rate * time);
	}
	return std::pair<std::vector<double>, std::vector<double>> {call_prices, put_prices};
}
