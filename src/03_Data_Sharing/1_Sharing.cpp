#include <iostream>
#include <thread>
#include <vector>

constexpr int kIncrements = 1'000'000;

volatile int counter = 0;

void increment_many() {
	for (int i = 0; i < kIncrements; ++i) 
		counter = counter + 1; // load, add, store are the three steps another thread can slip between
}

int main() {
	// Readers only always correct
	const std::vector<int> prices{ 10, 20, 30, 40 };
	long long s1 = 0, s2 = 0;
	std::thread r1([&] {for (int p : prices) s1 += p; });
	std::thread r2([&] {for (int p : prices) s2 += p; });
	r1.join();
	r2.join();
	std::cout << "two readers: " << s1 << " and " << s2 << " (always right)\n";


	// Two writes on the same int, it gives undefined behaviour
	// Race conditon
	std::thread w1(increment_many);
	std::thread w2(increment_many);
	w1.join();
	w2.join();
	std::cout << "expected counter: " << 2 * kIncrements << ", actual counter: " << counter << " (wrong)\n";
}