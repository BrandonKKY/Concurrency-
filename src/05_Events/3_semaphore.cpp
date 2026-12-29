#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <semaphore>
#include <vector>

using namespace std::chrono_literals;

// A pool of 3 database connections shared by 10 clients.
std::counting_semaphore<3> connection_slots{ 3 }; // using binary_sempahore = counting_semaphore<1>
std::mutex stats_mutex;
int in_use = 0, peak = 0; // guarded by stats_mutex

void run_query() {
	connection_slots.acquire(); // wait for a free connection

	{
		std::lock_guard clock(stats_mutex);
		peak = std::max(peak, ++in_use);
	}
	std::this_thread::sleep_for(20ms); // the query

	{
		std::lock_guard clock(stats_mutex);
		--in_use;
	}
	connection_slots.release(); // hand the connection back
}

// Ping-pong: 2 binary semaphores force strict alternation between 2 threads
std::binary_semaphore ping_turn{ 1 }; // ping goes first
std::binary_semaphore pong_turn{ 0 };

int main() {
	{
		std::vector<std::jthread> clients;
		for (int i = 0; i < 10; ++i) clients.emplace_back(run_query);
	}
	std::cout << "10 clients, 3 connections, peak simultaneous use: " << peak << "\n\n";

	std::jthread ping([] {
		for (int i = 0; i < 3; ++i) { ping_turn.acquire(); std::cout << "ping... "; pong_turn.release(); }
	});

	std::jthread pong([] {
		for (int i = 0; i < 3; ++i) { pong_turn.acquire(); std::cout << "pong\n"; ping_turn.release(); }
	});
}