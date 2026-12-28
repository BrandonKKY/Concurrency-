#include <mutex>
#include <thread>
#include <iostream>

constexpr bool DEMO_DEADLOCK = false; 

struct Account {
	std::mutex m;
	long long balance = 1'000'000; // guarded by m
};

void transfer_naive(Account& from, Account& to, int amount) {
	std::lock_guard lock_from(from.m);
	std::lock_guard lock_to(to.m); // Thread 1 -> a then b, Thread 2 -> b then a
	from.balance -= amount;
	to.balance += amount;
}

void transfer_safe(Account& from, Account& to, int amount) {
	std::scoped_lock lock(from.m, to.m); // both or nothing, no deadlock
	from.balance -= amount;
	to.balance += amount;
}

int main() {
	Account a, b;
	auto transfer = DEMO_DEADLOCK ? transfer_naive : transfer_safe;

	std::thread t1([&] { for (int i = 0; i < 100'000; ++i) transfer(a, b, 1); });
	std::thread t2([&] { for (int i = 0; i < 100'000; ++i) transfer(b, a, 1); });
	t1.join();
	t2.join();

	std::cout << "a=" << a.balance << " b=" << b.balance << " total=" << a.balance + b.balance << '\n';
}