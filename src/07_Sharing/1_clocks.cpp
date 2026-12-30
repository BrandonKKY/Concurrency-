#include <chrono>
#include <iomanip>
#include <iostream>
#include <type_traits>
#include <thread>

template <typename Clock>
void describe(const char* name) {
	using P = typename Clock::period;
	std::cout << std::left << std::setw(24) << name << "is_steady=" << std::boolalpha << Clock::is_steady
		<< "  tick=" << P::num << "/" << P::den << " s\n";
}

int main() {
	describe<std::chrono::system_clock>("system_clock");
	describe<std::chrono::steady_clock>("steady_clock");
	describe<std::chrono::high_resolution_clock>("high_resolution_clock");
	std::cout << "high_resolution_clock is steady_clock? "
		<< std::is_same_v<std::chrono::high_resolution_clock, std::chrono::steady_clock> << '\n'
		<< "high_resolution_clock is system_clock? "
		<< std::is_same_v<std::chrono::high_resolution_clock, std::chrono::system_clock> << "\n\n";

	// Measure with steady_clock...
	auto start = std::chrono::steady_clock::now();
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	auto elapsed = std::chrono::steady_clock::now() - start;
	std::cout << "Slept " << std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count() << "ms\n";

	// ...show dates with system_clock (C++20 can print it directly, in UTC).
	std::cout << "system_clock now (UTC): "
		<< std::chrono::floor<std::chrono::minutes>(std::chrono::system_clock::now()) << '\n';

}
