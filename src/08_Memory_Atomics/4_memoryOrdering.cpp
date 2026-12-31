#include <iostream>
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>

// Part 1: message passing with release / acquire
std::string payload{ "DUMMY" };				// plain data, NOT atomic
std::atomic<bool> ready{ false };

void producer() {
	payload = "order #42: BUY 100 @ 101.25";           // (1)
	ready.store(true, std::memory_order_release);      // (2) publish: (1) can't move below this
}

void consumer() {
	while (!ready.load(std::memory_order_acquire)) {}  // (3) synchronizes-with (2)
	std::cout << "consumer read: " << payload << '\n'; // (4) (1) happens before (4): guaranteed
}

// Part B: proof that your CPU reorders (the "store buffer" litmus test)
// our slide example
// reordering anything weaker than seq_cst: YES, even on x86

struct TwoThreadSync { // tiny spin barrier so both threads start each round together
	std::atomic<unsigned> arrived{ 0 };
	void sync(unsigned round) {
		arrived.fetch_add(1);
		while (arrived.load() < 2 * round) {}
	}
};

template <std::memory_order Store, std::memory_order Load>
long long count_both_zero(unsigned rounds) {
	std::atomic<int> x{ 0 }, y{ 0 }; // 2 shared variables
	int r1 = 0, r2 = 0;				 // what each thread read
	TwoThreadSync s;				 // meeting point

	std::thread other([&] {
		for (unsigned i = 1; i <= rounds; ++i) {
			s.sync(2 * i - 1);	// wait to start
			y.store(1, Store);	// write mine
			r2 = x.load(Load);	// read theirs
			s.sync(2 * i);		// report finished
		}
	});

	long long both_zero = 0;
	for (unsigned i = 1; i <= rounds; ++i) {
		s.sync(2 * i - 1);
		x.store(1, Store);
		r1 = y.load(Load);
		s.sync(2 * i);
		if (r1 == 0 && r2 == 0) ++both_zero;
		x.store(0, std::memory_order_relaxed);
		y.store(0, std::memory_order_relaxed);
	}

	other.join();
	return both_zero;
}

int main() {
	std::thread c(consumer), p(producer);
	p.join();
	c.join();

	constexpr unsigned kRounds = 1'000'000;
	using std::memory_order;
	std::cout << "\nstore-buffer test, " << kRounds << " rounds, times BOTH loads saw 0:\n"
		<< " relaxed:          " << count_both_zero<memory_order::relaxed, memory_order::relaxed>(kRounds) << '\n'
		<< " released/acquire: " << count_both_zero<memory_order::release, memory_order::acquire>(kRounds) << '\n'
		<< " seq_cst:          " << count_both_zero<memory_order::seq_cst, memory_order::seq_cst>(kRounds) << '\n';
}