#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <queue>
#include <optional>
#include <vector>


template <typename T>
class ThreadSafeQueue {
public:
	void push(T value) {
		{
			std::lock_guard lock (m_);
			queue_.push(std::move(value));
;		}
		cv_.notify_one(); // notify after unlocking
	}

	// Blocks until there's an item
	std::optional<T> wait_and_pop() {
		std::unique_lock lock(m_); // wait() needs a unique_lock
		cv_.wait(lock, [&] { return !queue_.empty() || closed_; }); // prevents spirious wake
		if (queue_.empty()) return std::nullopt; // closed and drained
		T value = std::move(queue_.front());
		queue_.pop();
		return value;
	}

	void close() {
		{
			std::lock_guard lock(m_);
			closed_ = true;
		}
		cv_.notify_all(); // wake EVERY sleeper so that they can all see the queue is closed
	}

private:
	std::mutex m_;
	std::condition_variable cv_;
	std::queue<T> queue_;
	bool closed_ = false;
};


int main() {
	ThreadSafeQueue<int> orders;
	std::mutex print_mutex;

	std::vector<std::thread> chefs;
	for (int id = 1; id <= 3; ++id)
		chefs.emplace_back([&, id] {
			int cooked = 0;
			while (auto order = orders.wait_and_pop()) ++cooked; // sleeps whenever
			std::lock_guard lock(print_mutex);
			std::cout << "chef " << id << " cooked " << cooked << " orders\n";		
		});

	for (int i = 0; i < 30'000; ++i) orders.push(i);
	orders.close();
	for (auto& chef : chefs) chef.join();
}