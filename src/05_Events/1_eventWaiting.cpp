#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

void report(const char* how, Clock::time_point read_at, long long checks) {
	auto late = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - read_at);
	std::cout << how << "noticed " << late.count() << " us late, checked " << checks << " times\n";
}

int main() {
	{	// Busy-wait (spin)
		std::atomic<bool> ready{ false };
		Clock::time_point ready_at;
		std::thread cook([&] { std::this_thread::sleep_for(200ms); ready_at = Clock::now(); ready = true; });
		long long checks = 0;
		while (!ready) ++checks; // Just constantly checks
		report("spin:		 ", ready_at, checks);
		cook.join();
	}

	{	// Sleep and re-check
		std::atomic<bool> ready{ false };
		Clock::time_point ready_at;
		std::thread cook([&] { std::this_thread::sleep_for(200ms); ready_at = Clock::now(); ready = true; });
		long long checks = 0;
		while (!ready) { ++checks; std::this_thread::sleep_for(50ms); } // Checks then goes to bed
		report("sleep-poll:  ", ready_at, checks);
		cook.join();
	}

	{	// Condition variable: sleep until notified
		std::mutex m;
		std::condition_variable cv;
		bool ready{ false }; // guarded by m
		Clock::time_point ready_at;
		std::thread cook([&] { 
			std::this_thread::sleep_for(200ms); 
			{
				std::lock_guard lock(m);
				ready_at = Clock::now();
				ready = true;
			}
			cv.notify_one();
		});
		long long checks = 0;
		std::unique_lock lock (m); // only lock compatible with condition_variable, locking the mutex
		cv.wait(lock, [&] {++checks; return ready; }); // reliqush the control of the mutex
		report("condvar:   ", ready_at, checks);
		lock.unlock();
		cook.join();
	}
}
