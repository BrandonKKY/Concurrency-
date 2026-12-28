// 1.1 Concurrency vs Parallelism
//
// Goal
//   See the difference between concurrency (several tasks in progress at once)
//   and parallelism (several tasks running at the same instant on different
//   cores), and measure how far adding threads speeds up CPU-bound work.
//
// Experiments
//   1. Two threads print "A" and "B" at the same time.
//   2. A fixed amount of work is split across 1, 2, 4, 8... threads and timed.
//
// Lessons learnt
//   - The order in which threads run is not guaranteed. The mix of A's and B's
//     can change on every run, so never rely on it.
//   - More threads only help while there are free hardware threads to run them.
//     On my machine (28 hardware threads) the time kept dropping as the count
//     got closer to 28.
//   - Going past that (32 threads) was slower. The extra threads have to share
//     cores, so the scheduler spends time switching between them.
//   - hardware_concurrency() is only a hint and may return 0, so have a fallback.
//   - An optimised build can delete a loop whose result is never used. volatile
//     keeps the work in place here so there is something to time.

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

void burn(unsigned long long iterations) {
	volatile unsigned long long sink = 0; //volatile stops the optimizer from removing the loop
	for (unsigned long long i = 0; i < iterations; ++i)
		sink += i;
}

double run_with_threads(unsigned thread_count, unsigned long long total_work) {
	auto start = std::chrono::steady_clock::now();

	std::vector<std::thread> threads;
	threads.reserve(thread_count);

	for (unsigned i = 0; i < thread_count; ++i) 
		threads.emplace_back(burn, total_work / thread_count);
	
	for (auto& t : threads) 
		t.join();

	std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
	
	return elapsed.count();
}

int main() {

	// Experiment 1: Non deterministic output from concurrent threads
	// No promise for who prints first
	std::thread a([]() { for (int i = 0; i < 40; ++i) { std::cout << "A"; } });
	std::thread b([]() { for (int i = 0; i < 40; ++i) { std::cout << "B"; } });
	a.join();
	b.join();

	std::cout << "\n\n";

	// Experiment 2: hardware threads vs how many threads we can spawn and the speedup
	// how much parallelism is actualy at play?
	unsigned hw = std::thread::hardware_concurrency(); // a hint, not a guarantee
	std::cout << "Hardware concurrency: " << hw << "\n";
	if (hw == 0) hw = 2; // fallback


	constexpr unsigned long long total_work = 400'000'000;
	for (unsigned n = 1; n <= hw * 4; n*= 2)
		std::cout << n << " thread(s): " << run_with_threads(n, total_work) << " ms\n";

}

