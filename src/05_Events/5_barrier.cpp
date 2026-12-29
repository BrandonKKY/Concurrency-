#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include <barrier>
#include <string>

int main() {
	constexpr int kPlayers = 2;
	constexpr int kMatches = 3;
	std::mutex print_mutex;
	int match = 1;

	// Runs once per phase, after everyone has arrived
	// Must be noexcept
	auto handshake = [&]() noexcept {
		std::cout << "--- board ready, handshake, match " << match++ << " begins ---\n";
	};
	std::barrier table(kPlayers, handshake);

	auto player = [&](const std::string& name) {
		for (int m = 1; m <= kMatches; ++m) {
			{
				std::lock_guard lock(print_mutex);
				std::cout << name << " sets up the pieces\n";
			}
			table.arrive_and_wait(); // phase ends when both players arrive
			{
				std::lock_guard lock(print_mutex);
				std::cout << name << " plays match " << m << '\n';
			}
		}
	};

	std::jthread white(player, "white");
	std::jthread black(player, "black");
}