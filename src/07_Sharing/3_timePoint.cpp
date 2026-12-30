#include <chrono>
#include <iostream>
#include <thread>


using namespace std::chrono_literals;
namespace chr = std::chrono;

// time_point<Clock, Duration> = "this much Duration since Clock's epoch"
int main() {
	auto now = chr::steady_clock::now();
	std::cout << "steady_clock: " << now.time_since_epoch().count() << " ticks since ITS epoch\n";

	// time_point + duration = time_point
	auto deadline = now + 250ms;
	std::this_thread::sleep_until(deadline);

	// time_point - time_point = duration
	auto overshoot = chr::steady_clock::now() - deadline;
	std::cout << "woke up " << chr::duration_cast<chr::microseconds>(overshoot).count()
			  << " us after the deadline\n";

	// auto nonsense = chr::steady_clock::now() - chr::system_clock::now(); 

	// Granularity: the same instant at different resolutions 
	auto sys_now = chr::system_clock::now();
	auto to_the_second = chr::floor<chr::seconds>(sys_now);
	auto to_the_day = chr::floor<chr::days>(sys_now);
	std::cout << "seconds since 1970-01-01 UTC: " << to_the_second.time_since_epoch().count() << '\n';

	// C++20 calendar types sit on top of time points
	chr::year_month_day today{ to_the_day };
	chr::year_month_day in_a_week{ to_the_day + chr::days{ 7 } };
	std::cout << "today (UTC): " << today << '\n'
		      << "in one week: " << in_a_week << '\n';
}