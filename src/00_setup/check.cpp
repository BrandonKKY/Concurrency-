// Toolchain check: prints which concurrency features this compiler and
// standard library support. Not an exercise; safe to delete.
#include <iostream>
#include <version>

// A defined feature macro stringifies to its value ("201911L"); an undefined
// one stringifies to its own name ("__cpp_lib_...").
#define STR_IMPL(x) #x
#define STR(x) STR_IMPL(x)
#define SHOW(macro, what) show(STR(macro), what)

void show(const char* value, const char* what) {
    std::cout << (value[0] == '_' ? "  no   " : "  yes  ") << what << '\n';
}

int main() {
    std::cout << "__cplusplus = " << __cplusplus << "\n\n";

    std::cout << "C++20\n";
    SHOW(__cpp_lib_jthread, "std::jthread, std::stop_token");
    SHOW(__cpp_lib_semaphore, "std::counting_semaphore");
    SHOW(__cpp_lib_latch, "std::latch");
    SHOW(__cpp_lib_barrier, "std::barrier");
    SHOW(__cpp_lib_atomic_wait, "std::atomic wait/notify");
    SHOW(__cpp_lib_syncbuf, "std::osyncstream");
    SHOW(__cpp_impl_coroutine, "coroutines");
    std::cout << "C++23\n";
    SHOW(__cpp_lib_generator, "std::generator");
    SHOW(__cpp_lib_print, "std::print");
    std::cout << "C++26\n";
    SHOW(__cpp_lib_senders, "std::execution (senders/receivers)");
    SHOW(__cpp_lib_hazard_pointer, "std::hazard_pointer");
    SHOW(__cpp_lib_rcu, "std::rcu_domain");
}
