#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <numeric>

std::mutex m;
std::vector<int> shared_data; //guarded by m

// Hold the lock only while touching shared state
void process_batch() {
	std::unique_lock lock(m);
	std::vector<int> local = shared_data; // copy shared data
	lock.unlock();						  // unlock before processing

	long long sum = std::accumulate(local.begin(), local.end(), 0LL);

	lock.lock(); // lock again to update shared state
	shared_data.push_back(static_cast<int>(sum));
} // dtor unlocks only if we still own it

std::unique_lock<std::mutex> prepare_and_lock() {
	std::unique_lock<std::mutex> lock(m);
	shared_data.push_back(100); 
	return lock; // ownership moves out, mutex stays locked
}	

int main() {
	std::cout << std::boolalpha;
	shared_data = { 1, 2, 3 };
	process_batch();  // 1,2,3,6

	{
		auto lock = prepare_and_lock();
		std::cout << "caller owns the lock? " << lock.owns_lock() << ", items: " << shared_data.size() << '\n';
	}

	// {1,2,3,6,100}
	// try_to_lock: don't block if someone else has it
	std::unique_lock held(m); // taken
	std::thread t([] {
		std::unique_lock<std::mutex> attempt(m, std::try_to_lock);
		std::cout << "other thread got the lock? " << attempt.owns_lock() << '\n';
	});
	t.join();
	held.unlock();

	// defer_lock: construct unlocked, lock later
	std::mutex a, b;
	std::unique_lock la(a, std::defer_lock);
	std::unique_lock lb(b, std::defer_lock);
	std::lock(la, lb); // deadlock free acquistion 
	std::cout << "own a? " << la.owns_lock() << ", own b? " << lb.owns_lock() << "\n";
	// (std::adopt_lock is the opposite: "I already locked it, just take ownership.")

	// The price of flexibility
	std::cout << "sizeof(lock_guard) =  " << sizeof(std::lock_guard<std::mutex>)
		      << ", sizeof(unique_lock) = " << sizeof(std::unique_lock<std::mutex>) << "\n";
}