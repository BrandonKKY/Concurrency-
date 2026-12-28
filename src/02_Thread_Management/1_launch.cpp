// 2.1 Launching a Thread and Passing Arguments
//
// Goal
//   Learn the different things a std::thread can run, and how arguments get
//   from the launching thread to the new one.
//
// What is covered
//   - Launching with: a function, a function object, a lambda, a member function
//   - Passing arguments: by copy, by reference (std::ref), by move (std::move)
//
// Lessons learnt
//   - Most vexing parse: std::thread t(Task()); declares a function instead of
//     starting a thread. Use braces: std::thread t(Task{});
//   - For a member function, pass the member pointer, then the object, then the
//     arguments: std::thread t(&Greeter::greet, &g, name);
//   - Arguments are copied into the thread by default, even if the function takes
//     a reference. Use std::ref to share the original.
//   - Move-only types such as std::unique_ptr need std::move. Afterwards the
//     thread owns the value and the original pointer is empty.
//   - With std::ref or a pointer such as &g, the original must outlive the
//     thread's use of it. Joining before it goes out of scope ensures that.

#include <atomic>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

void hello() { std::cout << "Hello from a plain function\n"; }

struct BackGroundTask {
	void operator()() { std::cout << "Hello from a function object\n"; }
};

struct Greeter {
	void greet(const std::string& name) { std::cout << "Hello, " << name << ", from a member function\n"; }
};

void add_one(int& value) { ++value; }

void take_ownership(std::unique_ptr<int> p) { std::cout << "Value: " << *p << "\n"; }

int main() {
	std::cout << "main thread id: " << std::this_thread::get_id() << "\n";

	// A function
	std::thread t1(hello);
	t1.join();

	// A function object
	std::thread t2(BackGroundTask{}); // Most vexing parse, use braces to avoid it, most vexing parse = anything that can be interpreted as a function declaration will be interpreted as a function declaration
	t2.join();

	// A lambda function
	std::thread t3([]() { std::cout << "Hello from a lambda function\n"; });
	t3.join();

	// Memmver function, member pointer then the object then the arguments
	Greeter g;
	std::thread t4(&Greeter::greet, &g, std::string("Brandon"));
	t4.join();

	// Arguments are copied by default, use std::ref to pass by reference
	int counter = 0;
	std::thread t5(add_one, std::ref(counter));
	t5.join();
	std::cout << "Counter: " << counter << "\n";

	// Move only 
	auto p = std::make_unique<int>(42);
	std::thread t6(take_ownership, std::move(p));
	t6.join();

	std::cout << "p in main is now " << (p ? "still set" : "empty") << "\n";
}