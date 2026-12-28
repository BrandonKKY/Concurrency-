#include <chrono>
#include <iostream>
#include <thread>
#include <atomic>
#include <cmath>

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

double ms_since(Clock::time_point start) {
	return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

double sum_of_sines(long long begin, long long end) {
	double sum = 0;

	for (long long i = begin; i < end; ++i)
		sum += std::sin(static_cast<double>(i));

	return sum;
}

int main() {
	// Seperation
	std::atomic<bool> done{ false };
	std::thread worker([&]() {
		std::this_thread::sleep_for(1200ms); // pretend: a download or a long computation
		done = true;
	});

	while (!done) {
		std::cout << "UI: still responsive...\n";
		std::this_thread::sleep_for(300ms);
	}

	worker.join();
	std::cout << "UI: worker finished!\n\n";

	//Parallelism
	constexpr long long N = 400'000'000;
	auto start = Clock::now();
	double serial = sum_of_sines(0, N);
	std::cout << "1 thread: " << ms_since(start) << " ms (sum " << serial << ")\n";

	start = Clock::now();	
	double left = 0;
	std::thread helper([&]() { left = sum_of_sines(0, N / 2); });
	double right = sum_of_sines(N / 2, N);
	helper.join();
	std::cout << "2 threads: " << ms_since(start) << " ms (sum " << left + right << ")\n\n";
}