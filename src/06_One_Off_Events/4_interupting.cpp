#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <stop_token>
#include <thread>

using namespace std::chrono_literals;

int main() {
	// std::jthread hands the lambda a std::stop_token.
	// its destructor calls request_stop() and THEN join().
	{
		std::jthread jworker([](std::stop_token token) {
			int ticks = 0;
			while (!token.stop_requested()) { ++ticks; std::this_thread::sleep_for(10ms); }
			std::cout << "jthread worker stopped after " << ticks << " ticks\n";
		});
		std::this_thread::sleep_for(100ms);
	} // ~jthread: request_stop(); join();

	// Interrupting a BLOCKING wait: condition_variable_any::wait takes a stop_token.
	std::mutex m;
	std::condition_variable_any cv;
	std::queue<int> jobs; // guarded by m
	std::jthread consumer([&](std::stop_token token) -> void {
		std::unique_lock lock(m);
		while (true) {
			// Returns when the predicate is true OR a stop was requested.
			if (!cv.wait(lock, token, [&]{ return !jobs.empty(); })) break; // false => stopped
			jobs.pop();
		}
		std::cout << "consumer woke from its wait because stop was requested\n";
	});

	// stop_callback: run code (on the requesting thread) the moment a stop is requested.
	std::stop_callback on_stop(consumer.get_stop_token(), [] { std::cout << "stop_callback: cleanup hooked ran\n";});

	std::this_thread::sleep_for(100ms);
	consumer.request_stop();
}