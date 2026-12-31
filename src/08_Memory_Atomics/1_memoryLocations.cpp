#include <iomanip>
#include <iostream>
#include <thread>
#include <future>

struct Separate { unsigned short a; unsigned short b; }; // 2 memory locations
struct Packed   { unsigned a : 12;  unsigned b : 20; };  // 1 storage unit (typically)
struct Split    { unsigned a : 12;  unsigned : 0; unsigned b : 20; }; // zero-width bit-field splits allocation

template <typename T>
void hammer(const char* name) {
    std::promise<void> startSource;
    auto startToken = startSource.get_future();

    constexpr unsigned N = 4000; // fits in 12 bits (max 4095)
    volatile T s{};

    std::thread t1([&] { startToken.wait(); for (unsigned i = 0; i < N; ++i) s.a = s.a + 1; }); // thread 1 only touches s.a
    std::thread t2([&] { startSource.set_value(); for (unsigned i = 0; i < N; ++i) s.b = s.b + 1; }); // thread 2 only touches s.b
    t1.join();
    t2.join();

    bool ok = (s.a == N) && (s.b == N);
    std::cout << std::left << std::setw(9) << name
        << "sizeof=" << sizeof(T)
        << "  a=" << std::setw(5) << s.a
        << "  b=" << std::setw(5) << s.b
        << (ok ? "  ok\n" : "  <- updates lost!\n");
}

int main() {
    for (int run = 0; run < 3; ++run) {
        hammer<Separate>("Separate");
        hammer<Packed>  ("Packed");
        hammer<Split>   ("Split");
        std::cout << '\n';
    }
}