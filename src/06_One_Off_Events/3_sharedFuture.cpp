#include <future>
#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>
#include <string>

using namespace std::chrono_literals;

int main() {
	std::promise<int> starting_gun;
	std::shared_future<int> start = starting_gun.get_future().share(); // future -> shared_future
	std::mutex print_mutex;

	std::vector<std::thread> runners;
	for (int id = 1; id <= 4; ++id) {
		runners.emplace_back([start, id, &print_mutex] -> void {
			int lanes = start.get(); // every copy may call get()
			std::lock_guard lock(print_mutex);
			std::cout << "runner " << id << " is off (" << lanes << " lanes)\n";
			});
	}

	std::this_thread::sleep_for(200ms);
	starting_gun.set_value(4); // one set_value wakes ALL of them
	for (auto& r : runners) r.join();

	// Contrast with a plain std::future: get() consumes the result.
	std::promise<int> p;
	std::future<int> f = p.get_future();
	p.set_value(1);
	f.get();
	std::cout << std::boolalpha << "plain future still valid after get()? " << f.valid() << '\n';
	// Sharing ONE shared_future object by reference across threads is a data race. Copy it.
}