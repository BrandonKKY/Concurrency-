#include <iostream>
#include <atomic>
#include <thread>
#include <vector>

std::atomic<int> counter{ 0 };

struct Small  { int x, y; };       //  8 bytes
struct Pair16 { long long a, b; }; // 16 bytes
struct Big    { char bytes[64]; }; // 64 bytes

int main() {
	// 1) The 3.1 race, fixed
	{
		std::vector<std::jthread> threads;
		for (int t = 0; t < 4; ++t)
			threads.emplace_back([] {for (int i = 0; i < 1'000'000; ++i) counter.fetch_add(1); });
	}
	std::cout << "atomic counter: " << counter << " (always 4000000)\n\n";

	// 2) Are they always lock-free? No. Large types may be implemented with a hidden lock
	std::cout << std::boolalpha
		<< "atomic<int>    always lock-free: " << std::atomic<int>::is_always_lock_free << '\n'
		<< "atomic<Small>  always lock-free: " << std::atomic<Small>::is_always_lock_free << '\n'
		<< "atomic<Pair16> always lock-free: " << std::atomic<Pair16>::is_always_lock_free << '\n'
		<< "atomic<Big>    always lock-free: " << std::atomic<Big>::is_always_lock_free << "\n\n";
	// std::atomic_flag is the ONLY type guaranteed to be lock-free on every platform

	// 3) The interface
	std::atomic<int> x{ 5 };
	x.store(10);			   // write
	int v   = x.load();		   // read
	int old = x.fetch_add(3);  // returns the OLD value (10): x is now 13
	int now = ++x;             // returns the NEW value (14) as a plain int, not a reference
	std::cout << "load=" << v << " fetch_add returned " << old << ", ++x returned " << now << '\n';
	// std::atomic<int> y = x; // won't compile: no copy (a copy would touch two locations at once)

	// 4) Two atomic operations are NOT one atomic operation:
	//		if (x.load() == 14) x.store(0); // another thread can change x in between 
	//		-> use compare_exchange (8.3) when the update depends on the current value


}

