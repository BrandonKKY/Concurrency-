#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include <latch>

using namespace std::chrono_literals;

int main() {
	constexpr int kHorses = 5;
	std::latch gates { kHorses }; // opens when all hroses have arrived
	std::latch finish{ kHorses }; // main waits for every horse to cross the line
	std::mutex print_mutex;

	std::vector<std::jthread> horses;
	for (int id = 1; id <= kHorses; ++id) {
		// why the id by copy, bc by the time this thread is created we might have incremented the id 
		horses.emplace_back([&, id] {
			std::this_thread::sleep_for(40ms * id); // walking up to the gate
			{
				std::lock_guard lock(print_mutex);
				std::cout << "horse " << id << " at the gate\n";
			}
			gates.arrive_and_wait(); // count_down() + wait()

			std::this_thread::sleep_for(30ms * (kHorses - id + 1)); // the race itself
			{
				std::lock_guard lock(print_mutex);
				std::cout << "horse " << id << " finished\n";
			}
			finish.count_down(); // report in, dont wait
		});
	}

	gates.wait(); // main can wait too, without counting down
	{
		std::lock_guard lock(print_mutex);
		std::cout << "--- gates open, and they're off! ---\n";
	}

	finish.wait();
	std::cout << "race over. A latch can't be reset: the next race needs a new latch or an std::barrier\n";
}