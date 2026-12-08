/**
 * @mainpage Моделирование курса валют методом Монте-Карло
 *
 * @section intro Введение
 * Реализована симуляция многомерного геометрического броуновского движения (GBM) для оценки цен коррелированных валютных пар.
 *
 * @section usage Пример использования
 * @code
 * #include "monte_carlo.h"
 * 
 * MonteCarloCorrelatedSimulator sim(1., 252, 10000);
 *
 * std::vector<double> s0 = {1.10, 1.25};
 * std::vector<double> mu = {0.0, 0.0};
 * std::vector<double> sigma = {0.1, 0.1};
 * std::vector<double> corr = {
 *     1.0, 0.0,
 *     0.0, 1.0
 * };
 *
 * MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr);
 *
 * auto prices = sim.option_prices({1.11, 1.26}, 0.05);
 * @endcode
 */
#ifndef MONTE_CARLO_H
#define MONTE_CARLO_H

#include <vector>
#include <optional>

/**
 * @brief Симуляция геометрического броуновского движения (GBM).
 * @deprecated Используйте класс MonteCarloCorrelatedSimulator.
 * @param s0 Начальная цена валюты.
 * @param mu Ожидаемая доходность (тренд).
 * @param sigma Волатильность.
 * @param time Время в годах.
 * @param steps Количество шагов.
 * @param simulations Количество симуляций.
 * @return std::vector<double> Массив конечных цен.
 */
[[deprecated]] std::vector<double> simulate(double s0, double mu, double sigma, double time, int steps, int simulations);

/**
 * @enum MonteCarloStatus
 * @brief Коды возможных ошибок.
 */
enum class MonteCarloStatus {
	success,                   ///< Успешное исполнение.
	vector_size_mismatch,      ///< Векторы начальных цен, ожидаемых доходностей, волатильностей и матрица корреляций имеют разные размерности.
	non_positive_matrix,       ///< Матрица корреляций не является положительно определённой.
};

/**
 * @class MonteCarloCorrelatedSimulator
 * @brief Симуляция геометрического броуновского движения (GBM) для портфеля коррелированных валютных пар.
 */
class MonteCarloCorrelatedSimulator {
private:
	double time;                                  ///< Время до экспирации (в годах)
	int steps;                                    ///< Количество шагов по времени
	int simulations;                              ///< Количество симуляций (путей)
	size_t num_assets = 0;                        ///< Количество активов (валютных пар)
	std::vector<double> s0;                       ///< Начальные цены активов
	std::vector<double> mu;                       ///< Ожидаемая доходность (дрифт)
	std::vector<double> sigma;                    ///< Волатильность

	std::vector<double> cholesky_matrix;          ///< Нижнетреугольная матрица Холецкого
	
	std::vector<double> S;                        ///< Цены в момент экспирации

	/**
	 * @brief Вычисляет разложение Холецкого для матрицы корреляций.
	 * @param corr_matrix Симметричная положительно определенная матрица корреляций.
	 * @return bool false если матрица не является положительно определенной, true иначе.
	 */
	bool compute_cholesky(const std::vector<double>& corr_matrix);

public:
	/**
	 * @brief Конструктор симулятора.
	 * @param time Время в годах.
	 * @param steps Количество шагов.
	 * @param simulations Количество симуляций.
	 */
	MonteCarloCorrelatedSimulator(double time, int steps, int simulations) : time(time), steps(steps), simulations(simulations) {}

	/**
	 * @brief Запуск симуляции.
	 * @param initial_prices Вектор начальных цен.
	 * @param drifts Вектор ожидаемых доходностей.
	 * @param volatilities Вектор волатильностей.
	 * @param corr_matrix Матрица корреляций.
	 * @return MonteCarloStatus Код ошибки.
	 */
	MonteCarloStatus simulate(
		const std::vector<double>& initial_prices,
		const std::vector<double>& drifts,
		const std::vector<double>& volatilities,
		const std::vector<double>& corr_matrix
	);
	
	/**
	 * @brief Оценка цен опционов Call и Put.
	 * @details Поведение не определено при использовании до вызова функции simulate() или если simulate() вернуло не MonteCarloStatus::success.,
	 * @param strikes Вектор цен исполнения (страйков).
	 * @param risk_free_rate Безрисковая процентная ставка.
	 * @return std::optional<std::pair<std::vector<double>, std::vector<double>>> Пара векторов: (цены Call, цены Put), или ничего, если длина вектора страйков не совпадает с количеством активов.
	 */
	std::optional<std::pair<std::vector<double>, std::vector<double>>> option_prices(const std::vector<double>& strikes, double risk_free_rate) const;
};

#endif
