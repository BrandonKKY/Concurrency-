#include <mutex>
#include <thread>
#include <iostream>
#include <vector>
#include <chrono>

std::mutex m;
long long total = 0; // guarded by m

// Lock on every element: correct, but the threads fight over the mutex 20 million times
void lock_every_iteration(const std::vector<int>& v, size_t begin, size_t end) {
	for (size_t i = begin; i < end; ++i) {
		std::lock_guard lock(m);
		total += v[i];
	}
}

// Lock around the whole loop: correct, but now the threads just take turns. Serial code.
void lock_around_everything(const std::vector<int>& v, size_t begin, size_t end) {
	std::lock_guard lock(m);
	for (size_t i = begin; i < end; ++i) total += v[i];
}

// Do the work on private data, lock ONCE to publish the result.
void accumulate_then_lock_once(const std::vector<int>& v, size_t begin, size_t end) {
	long long local = 0;
	for (size_t i = begin; i < end; ++i) local += v[i];
	std::lock_guard lock(m);
	total += local;
}

using Strategy = void (*)(const std::vector<int>&, size_t, size_t);

void run(const char* name, Strategy strategy, const std::vector<int>& v, unsigned threads) {
	total = 0;
	auto start = std::chrono::steady_clock::now();

	{
		std::vector<std::jthread> ts;
		ts.reserve(threads);
		size_t chunk = v.size() / threads;
		for (unsigned t = 0; t < threads; ++t) {
			size_t begin = t * chunk;
			size_t end = (t + 1 == threads) ? v.size() : begin + chunk;
			ts.emplace_back(strategy, std::cref(v), begin, end);
		}
	}

	std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start;
	std::cout << name << ms.count() << " ms (total " << total << ")\n";
}

int main() {
	std::vector<int> v(20'000'000, 1);
	unsigned threads = std::max(2U, std::thread::hardware_concurrency());
	std::cout << threads << " threads\n";
	run("A. lock every iteration:    ", lock_every_iteration,      v, threads);
	run("B. lock around everything:  ", lock_around_everything,    v, threads);
	run("C. accumulate, lock once:   ", accumulate_then_lock_once, v, threads);
}
