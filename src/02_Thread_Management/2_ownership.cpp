// 2.2 Thread Ownership and Completion
//
// Goal
//   Understand who is responsible for a running thread, and make sure it is
//   always joined, even when an exception is thrown.
//
// What is covered
//   - joinable() before and after join()
//   - ThreadGuard: an RAII class that joins a thread in its destructor
//   - Returning a std::thread from a function (make_worker)
//
// Lessons learnt
//   - A std::thread is joinable until it is joined, detached or moved from.
//   - Destroying a std::thread that is still joinable calls std::terminate and
//     ends the program, so every thread needs a clear owner.
//   - A manual join() is skipped if an exception is thrown before it. A guard's
//     destructor still runs while the stack unwinds, so the join always happens.
//   - Declare the guard after the thread. Locals are destroyed in reverse order,
//     so the guard joins the thread before the thread itself is destroyed.
//   - A std::thread can be moved but not copied, so exactly one object owns the
//     running thread. Returning one from a function hands over that ownership.
//   - C++20's std::jthread joins in its destructor, so it has this built in.
//   - A detached thread is "fire and forget". It must not touch anything that can die before it does, or it will be a dangling reference and undefined behavior.

#include <chrono>
#include <atomic>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

using namespace std::chrono_literals;

constexpr bool DEMO_TERMINATE = true;

class ThreadGuard {
public:

	explicit ThreadGuard(std::thread& t) : m_thread(t) {}

	// Destructor joins the thread if it is joinable
	~ThreadGuard() {
		if (m_thread.joinable()) 
			m_thread.join();
	}

	// Bc threads are not copyable, we delete its ctor and assignment operator
	ThreadGuard(const ThreadGuard&) = delete;
	ThreadGuard& operator=(const ThreadGuard&) = delete;

private:
	std::thread& m_thread;
};

// RVO, constructs it in the call site 
std::thread make_worker(int id) {
	return std::thread([id]() { std::cout << "Worker " << id << " is working...\n"; });
}

int main() {
	std::cout << std::boolalpha;

	std::thread t1([] {
		std::this_thread::sleep_for(100ms);
		std::cout << "t1 done\n";
		});

	std::cout << "t1 joinable before join? " << t1.joinable() << "\n";
	t1.join();
	std::cout << "t1 joinable after join? " << t1.joinable() << "\n";

	if (DEMO_TERMINATE) {
		std::thread oops([]{});
	}

	try {
		std::thread t2([] {std::cout << "t2 working\n"; });
		ThreadGuard guard(t2);
		throw std::runtime_error("something failed after launching t2");
	}
	catch (const std::exception& e) {
		std::cout << "Exception caught: " << e.what() << " and t2 was still joined\n";
	}

	// C++20 's std::jthread joins in its destructor, so it has this built in.
	{
		std::jthread t3([] {std::cout << "jthread t3 working\n"; });
	} // joined here automatically

	// Threads live happily in containers (because they're movable)
	std::vector<std::thread> workers;
	for (int i = 0; i < 3; ++i) workers.push_back(make_worker(10 + i));
	for (auto& w : workers) w.join();

	// detach(): fire and forget. THe thread must not touch anything that can die before it does
	std::thread daemon([] {});
	daemon.detach();
	std::cout << "daemon joinable after detach? " << daemon.joinable() << "\n";
}
