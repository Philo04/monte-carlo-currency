#include <iostream>
#include <string>
#include <cstdio>
#include <vector>
#include "monte_carlo.h"

int main(int argc, char** argv){
	std::vector<double> s0;                // Начальные цены валют
	std::vector<double> mu;                // Ожидаемая доходность (тренд)
	std::vector<double> sigma;             // Волатильность
	std::vector<double> corr_matrix;       // Матрица корреляций
	std::vector<double> strikes;           // Страйк
	double risk_free_rate = 0.1;           // Безрисковая процентная ставка
	double time = 1.0;                     // Время (1 год)
	int steps = 252;                       // Количество шагов (торговых дней в году)
	int simulations = 10000;               // Количество симуляций
	
	size_t num_assets = 1;
	bool input_s0 = false, input_mu = false, input_sigma = false, input_corr = false, input_strikes = false;
	
	std::cout << "Моделирование курсов коррелированных валют методом Монте-Карло (GBM)\n";
	
	for (int i = 1;i < argc;i++) {
		std::string arg = argv[i];
		int res = 2;
		auto parse_vector = [&i, &res, argv, argc](std::vector<double>& v, bool& flag){
			flag = true;
			v.clear();
			if(i + 1 >= argc){
				res = 0;
				return;
			}
			for(;;i++){
				double temp;
				if(i + 1 >= argc){
					res = 1;
					break;
				}
				res = std::sscanf(argv[i + 1], "%lf", &temp);
				if(res != 1){
					if(!v.empty()){
						res = 1;
					}
					break;
				}
				v.push_back(temp);
			}
		};
		if(arg == "--help"){
			std::cout << "Использование: " << argv[0] << " [ОПЦИИ]\n\n"
				<< "Опции:\n"
				<< "  --initial-price <double> <double> ...   Начальные цены валют (по умолчанию: 100.0 для всех валют)\n"
				<< "  --trend <double> <double> ...           Ожидаемая доходность (тренд) (по умолчанию: 0.05 для всех валют)\n"
				<< "  --volatility <double> <double> ...      Волатильность (по умолчанию: 0.2 для всех валют)\n"
				<< "  --correlation <double> <double> ...     Матрица корреляций, записанная по строкам (по умолчанию: единичная)\n"
				<< "                                          При использовании этой опции необходимо также использовать одну из опций:\n"
				<< "                                          --initial-price, --trend, --volatility или --strikes\n"
				<< "  --strikes <double> <double> ...         Страйки (по умолчанию: 50.0 для всех валют)\n"
				<< "  --risk-free-rate <double>               Безрисковая ставка (по умолчанию: 0.1)\n"
				<< "  --time <double>                         Время в годах (должно быть больше 0) (по умолчанию: 1.0)\n"
				<< "  --steps <int>                           Количество шагов (должно быть больше 0) (по умолчанию: 252)\n"
				<< "  --simulations <int>                     Количество симуляций (должно быть больше 0) (по умолчанию: 10000)\n"
				<< "  --help                                  Показать это сообщение и выйти\n";
			return 0;
		} else if(arg == "--initial-price"){
			parse_vector(s0, input_s0);
		} else if(arg == "--trend"){
			parse_vector(mu, input_mu);
		} else if(arg == "--volatility"){
			parse_vector(sigma, input_sigma);
		} else if(arg == "--correlation"){
			parse_vector(corr_matrix, input_corr);
		} else if(arg == "--strikes"){
			parse_vector(strikes, input_strikes);
		} else if(arg == "--risk-free-rate"){
			i++;
			if(i >= argc){
				res = 0;
			} else {
				res = std::sscanf(argv[i], "%lf", &risk_free_rate);
			}
		} else if(arg == "--time"){
			i++;
			if(i >= argc){
				res = 0;
			} else {
				res = std::sscanf(argv[i], "%lf", &time);
			}
		} else if(arg == "--steps"){
			i++;
			if(i >= argc){
				res = 0;
			} else {
				res = std::sscanf(argv[i], "%d", &steps);
			}
		} else if(arg == "--simulations"){
			i++;
			if(i >= argc){
				res = 0;
			} else {
				res = std::sscanf(argv[i], "%d", &simulations);
			}
		} else {
			std::cerr << "Ошибка: Неизвестный аргумент: " << arg << "\n"
				<< "Используйте --help для получения справки.\n";
			return 1;
		}
		if(res != 1){
			std::cerr << "Ошибка: значение " << arg << " некорректно или отсутствует\n"
				<< "Используйте --help для получения справки.\n";
			return 1;
		}
	}
	
	if (time <= 0) {
		std::cerr << "Ошибка: Время экспирации должно быть больше 0\n"
			<< "Используйте --help для получения справки.\n";
		return 1;
	}
	if (steps <= 0) {
		std::cerr << "Ошибка: Количество шагов должно быть больше 0\n"
			<< "Используйте --help для получения справки.\n";
		return 1;
	}
	if (simulations <= 0) {
		std::cerr << "Ошибка: Количество симуляций должно быть больше 0\n"
			<< "Используйте --help для получения справки.\n";
		return 1;
	}
	
	if(input_mu){
		num_assets = mu.size();
	} else if(input_sigma){
		num_assets = sigma.size();
	} else if(input_s0){
		num_assets = s0.size();
	} else if(input_strikes){
		num_assets = strikes.size();
	} else if(input_corr){
		std::cerr << "Ошибка: При использовании --correlation необходимо также использовать одну из опций:\n"
			<< "--initial-price, --trend, --volatility или --strikes\n"
			<< "Используйте --help для получения справки.\n";
		return 1;
	}
	
	if(!input_s0){
		s0.assign(num_assets, 100.0);
	}
	if(!input_mu){
		mu.assign(num_assets, 0.05);
	}
	if(!input_sigma){
		sigma.assign(num_assets, 0.2);
	}
	if(!input_strikes){
		strikes.assign(num_assets, 50.0);
	}
	if(!input_corr){
		corr_matrix.assign(num_assets * num_assets, 0.0);
		for(int i = 0;i < num_assets;i++){
			corr_matrix[i * num_assets + i] = 1.0;
		}
	}
	
	if (s0.size() != num_assets || mu.size() != num_assets || sigma.size() != num_assets || corr_matrix.size() != num_assets * num_assets || strikes.size() != num_assets){
		std::cerr << "Ошибка: Не совпадают размерности векторов, вводимых через\n"
			<< "--initial-price, --trend, --volatility, --correlation или --strikes\n"
			<< "Используйте --help для получения справки.\n";
		return 1;
	}

	std::cout << "Начальные цены:";
	for(const double& val : s0){
		std::cout << " " << val;
	}
	std::cout << "\nОжидаемые доходности:";
	for(const double& val : mu){
		std::cout << " " << val;//* 100 << "%";
	}
	std::cout << "\nВолатильности:";
	for(const double& val : sigma){
		std::cout << " " << val;//* 100 << "%";
	}
	std::cout << "\nМатрица корреляций:\n";
	for(int i = 0;i < num_assets;i++){
		for(int j = 0;j < num_assets;j++){
			std::printf("%10.4g ", corr_matrix[i * num_assets + j]);
		}
		std::cout << "\n";
	}
	std::cout << "Страйки:";
	for(const double& val : strikes){
		std::cout << " " << val;
	}
	std::cout << "\nБезрисковая ставка: " << risk_free_rate * 100 << "%\n"
		<< "Время: " << time << " г\n"
		<< "Количество симуляций: " << simulations << "\n\n";

	MonteCarloCorrelatedSimulator sim(time, steps, simulations);
	MonteCarloStatus status = sim.simulate(s0, mu, sigma, corr_matrix);
	switch(status){
		case MonteCarloStatus::success:
			break;
		case MonteCarloStatus::vector_size_mismatch:
			std::cerr << "Ошибка: Не совпадают размерности векторов начальных цен,\n"
				<< "ожидаемых доходностей, волатильностей и матрицы корреляций\n"
				<< "Пожалуйста, сообщите нам об этой ошибке.\n";
			return 1;
		case MonteCarloStatus::non_positive_matrix:
			std::cerr << "Ошибка: Введённая матрица корреляций не является положительно определённой.\n";
			return 2;
	}

	auto prices = sim.option_prices(strikes, risk_free_rate);
	if(!prices.has_value()){
		std::cerr << "Ошибка: Количество активов и страйков не совпадают\n"
			<< "Пожалуйста, сообщите нам об этой ошибке.\n";
		return 1;
	}
	
	std::cout << "Результаты\n" 
		<< "Номер актива   Цена call   Цена put\n";
	for(int i = 0;i < num_assets;i++){
		std::printf("%-12d   %-10.4g  %-10.4g\n", i + 1, prices->first[i], prices->second[i]);
	}

	return 0;
}
