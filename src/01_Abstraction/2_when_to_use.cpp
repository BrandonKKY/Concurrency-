// 1.2 When to Use Threads
//
// Goal
//   Try the two main reasons to use threads: keeping a program responsive
//   (separation) and finishing CPU-heavy work sooner (speedup).
//
// Experiments
//   1. Separation: a worker does something slow while the "UI" loop keeps going.
//   2. Speedup: one big sum is timed on 1 thread, then split across 2.
//
// Lessons learnt
//   - Separation is about responsiveness, not speed. The slow job takes just as
//     long, but the main loop is never stuck waiting for it.
//   - Use std::atomic for a flag that one thread writes while another reads it.
//     With a plain bool that would be a data race (undefined behaviour).
//   - Speedup works best when the work splits into independent parts. Each thread
//     has its own range and writes its own result, so no locking is needed.
//   - Reading `left` is safe only after join(), which guarantees that the helper
//     has finished and that its writes are visible to main.
//   - 2 threads were much faster than 1 for this work.
//   - Adding floating-point numbers in a different order can change the last few
//     digits, so the two sums may not match exactly.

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