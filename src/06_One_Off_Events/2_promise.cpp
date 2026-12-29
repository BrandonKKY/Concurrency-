#include <future>
#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>
#include <string>

using namespace std::chrono_literals;

int main() {
	// Send a value from a worker thread to main
	std::promise<std::string> promise;
	std::future<std::string> future = promise.get_future(); // grab the listening end first
	std::thread friend_thread([p = std::move(promise)]() mutable {
		std::this_thread::sleep_for(200ms);
		p.set_value("hello through the tin can"); // exactly once
	});

	std::cout << "main hears: " << future.get() << '\n';
	friend_thread.join();

	// Send an exception instead of a value
	std::promise<int> p2;
	std::future<int> f2 = p2.get_future();
	std::thread t2([&p2] {
		try {
			throw std::runtime_error("the line is busy");
		} catch (...) {
			p2.set_exception(std::current_exception());
		}
	});

	try {
		f2.get();
	}
	catch (const std::exception& e) {
		std::cout << "main hears an error: " << e.what() << '\n';
	}
	t2.join();

	// Hang up without saying anything: the future gets std::future_error (broken_promise)
	std::future<int> f3;
	{
		std::promise<int> p3;
		f3 = p3.get_future();
	} // p3 destroyed without set_value()
	try {
		f3.get();
	}
	catch (const std::future_error& e) {
		std::cout << "promise destroyed unset: " << e.code().message() << '\n';
	}

	// promise<void>: a one-shot "go" signal that carries no data
	std::promise<void> go;
	std::future<void> go_signal = go.get_future();
	std::thread runner([&go_signal] {
		go_signal.wait();
		std::cout << "runner: got the signal, running\n";
	});

	std::this_thread::sleep_for(100ms);
	go.set_value();
	runner.join();
}