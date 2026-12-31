#include <iostream>
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>

// 1) A lock built from atomic_flag. test_and_set returns true while someone else holds it
//	  C++20 wait()/notify_one() let a waiter sleep instead of spinning (futex-style)
class SpinLock {
public:
	void lock() {
		while (flag_.test_and_set()) // was it already set? then someone else owns it
			flag_.wait(true);		 // sleep until its no longer true
	}

	void unlock() {
		flag_.clear();
		flag_.notify_one();
	}

private:
	std::atomic_flag flag_; // C++20: default-constructed = clear
};

// 2) Build any atomic update with a CAS loop. Here: "store the max".
int fetch_max(std::atomic<int>& target, int value) { // Always returns the oldest value
	int expected = target.load();
	while (expected < value && !target.compare_exchange_weak(expected, value)) {
		// failed: 'expected' now holds the latest vlaue; loop re-checks it
	}
	return expected;
}

int main() {
	std::cout << std::boolalpha;

	SpinLock lock;
	long long counter = 0; // guarded by lock
	{
		std::vector<std::jthread> threads;
		for (int t = 0; t < 4; ++t)
			threads.emplace_back([&] {
				for (int i = 0; i < 250'000; ++i) {
					std::lock_guard guard(lock);
					++counter;

				}
			});
	}
	std::cout << "SpinLock-protected counter: " << counter << '\n';

	std::atomic<int> state{ 1 };
	int previous = state.exchange(2);
	std::cout << "exchange(2): previous=" << previous << ", now=" << state << '\n';

	int expected = 2;
	bool ok = state.compare_exchange_strong(expected, 3); // value is 2 -> becomes 3
	std::cout << "CAS(2 -> 3): " << ok << ", values" << state << '\n';

	expected = 2;
	ok = state.compare_exchange_weak(expected, 4); // value is 3 not 2 -> fails
	std::cout << "CAS(2 -> 4): " << ok << ", expected was updated to " << expected << '\n';

	std::atomic<int> highest{ 0 };
	{
		std::vector<std::jthread> threads;
		for (int t = 0; t < 4; ++t)
			threads.emplace_back([&, t] { for (int i = 0; i < 100'000; ++i) fetch_max(highest, t * 100'000 + i); });
	}
	std::cout << "fetch_max from 4 threads: " << highest << " (expected 399999)\n";

}