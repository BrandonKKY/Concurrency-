#include <future>
#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

long long ms_since(Clock::time_point t) {
	return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t).count();
}


int slow_square(int x) {
	std::this_thread::sleep_for(300ms);
	return x * x;
}

int main() {
	// Start work, keep going, collect the result later.
	std::future<int> f = std::async(std::launch::async, slow_square, 7);
	std::cout << "main keeps working while the square is computed...\n";
	std::cout << "result: " << f.get() << '\n'; // blocks until ready. get() works ONCE

	// Launch policies.
	auto which_thread = [] { return std::this_thread::get_id(); };
	auto a = std::async(std::launch::async, which_thread);
	auto d = std::async(std::launch::deferred, which_thread);
	std::cout << "main thread:      " << std::this_thread::get_id() << '\n'
		<< "launch::async:    " << a.get() << '\n'
		<< "launch::deferred: " << d.get() << '\n';
	// Default policy is asyc | deferred: the implementation picks. Be explicit when it matters

	// Exceptions cross threads: thrown in the task, rethrown by get()
	auto boom = std::async(std::launch::async, []() {throw std::runtime_error("failed on the worker"); });
	try {
		boom.get();
	}
	catch (const std::exception& e){
		std::cout << "caught on main: " << e.what() << '\n';
	}

	// a future from std::async BLOCKS in its destructor until the task is done
	auto start = Clock::now();  
	auto f1 = std::async(std::launch::async, slow_square, 1);
	auto f2 = std::async(std::launch::async, slow_square, 2);
	auto f3 = std::async(std::launch::async, slow_square, 3);
	f1.get(); f2.get(); f3.get();
	std::cout << "3 kept futures:	" << ms_since(start) << " ms (ran in parallel)\n";
}