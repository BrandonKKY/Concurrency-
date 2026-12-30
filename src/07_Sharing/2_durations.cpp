#include <chrono>
#include <iostream>
#include <ratio>
#include <thread>

using namespace std::chrono_literals; // 5s, 250ms, 10us ...
namespace chr = std::chrono;

// std::chrono::duration<Rep, Period>: a count of ticks (Rep) where each tick is Period seconds.
int main() {
	chr::duration<long long, std::milli> a{ 1500 }; // 1500 ms, spelled out
	chr::milliseconds b = 1500ms;                  // the same type, nicer
	auto c = 2s + 250ms;                           // mixed units: result uses the finer one (ms)
	std::cout << "a=" << a.count() << "ms b=" << b.count() << "ms c=" << c.count() << "ms\n"; 

	// Implicit conversions only when nothing is lost.
	chr::milliseconds fine = 3s;                     // 3000 ms
	// chr::seconds wont_compile = 3500ms;           // would silently drop 500 ms
	auto truncated = chr::duration_cast<chr::seconds>(3999ms); // 3 s: truncates toward zero
	auto rounded = chr::round<chr::seconds>(3500ms);           // 4 s  (also floor / ceil)
	std::cout << "3s = " << fine.count() << "ms, cast(3999ms) = " << truncated.count()
		<< "s, round(3500ms) = " << rounded.count() << "s\n";


	// Floating-point durations convert implicitly (no truncation possible).
	chr::duration<double> secs = 1234ms; //[cite: 12]
	std::cout << "1234ms = " << secs.count() << "s\n"; //[cite: 12]

	// Any tick you like: 60 fps frames.
	using frames = chr::duration<int, std::ratio<1, 60>>; // 16.6ms std::ratio<60>, std::ratio<1, 1000>[cite: 12]
	std::cout << "2s = " << chr::duration_cast<frames>(2s).count() << " frames\n"; //[cite: 12]

	// The everyday use: time_point - time_point = duration.
	auto start = chr::steady_clock::now(); //[cite: 12]
	std::this_thread::sleep_for(20ms); //[cite: 12]
	chr::duration<double, std::milli> took = chr::steady_clock::now() - start; //[cite: 12]
	std::cout << "sleep_for(20ms) took " << took.count() << " ms (never less, often a bit more)\n"; //[cite: 12]
}
