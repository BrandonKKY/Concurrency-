
#include <atomic>
#include <bitset>
#include <cstddef>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

namespace getcracked {

    template <typename T>
    class SPSCQ {
    public:
        explicit SPSCQ(std::size_t capacity) : capacity_{ capacity } {
            // Validate before allocating
            if (capacity < 2 || std::bitset<sizeof(std::size_t) * 8>(capacity).count() != 1) {
                throw std::logic_error("Capacity must be a power of 2, and greater than 1.");
            }
            items_ = std::make_unique<T[]>(capacity);
        }

        SPSCQ(const SPSCQ&) = delete;
        SPSCQ& operator=(const SPSCQ&) = delete;
        SPSCQ(SPSCQ&&) = delete;
        SPSCQ& operator=(SPSCQ&&) = delete;
        ~SPSCQ() = default;

        // Producer thread only
        bool push(const T& item) {
            const auto writeIdx = writeIdx_.load(std::memory_order_relaxed);
            const auto readIdx  = readIdx_.load(std::memory_order_acquire);   
            const auto nextWriteIdx = (writeIdx + 1) & (capacity_ - 1);

            if (nextWriteIdx == readIdx) return false; // full

            items_[writeIdx] = item;                                          
            writeIdx_.store(nextWriteIdx, std::memory_order_release);
            return true;
        }

        // Consumer thread only
        bool pop(T& item) {                                                   
            const auto readIdx  = readIdx_.load(std::memory_order_relaxed);   
            const auto writeIdx = writeIdx_.load(std::memory_order_acquire);

            if (readIdx == writeIdx) return false; // empty

            item = std::move(items_[readIdx]);
            readIdx_.store((readIdx + 1) & (capacity_ - 1), std::memory_order_release);
            return true;
        }

        // Snapshots: may be stale as soon as they return.
        // Call from the producer or consumer thread only.
        [[nodiscard]] bool full() const {
            const auto [readIdx, writeIdx] = getReadWriteIndex();
            return ((writeIdx + 1) & (capacity_ - 1)) == readIdx;
        }

        [[nodiscard]] std::size_t size() const {
            const auto [readIdx, writeIdx] = getReadWriteIndex();
            return (writeIdx - readIdx) & (capacity_ - 1); // handles wrap-around
        }

        [[nodiscard]] bool empty() const {
            const auto [readIdx, writeIdx] = getReadWriteIndex();
            return readIdx == writeIdx;
        }

    private:
        std::pair<std::size_t, std::size_t> getReadWriteIndex() const {
            return { readIdx_.load(std::memory_order_relaxed),
                     writeIdx_.load(std::memory_order_relaxed) };
        }

        std::size_t capacity_;
        std::unique_ptr<T[]> items_;

        // Separate cache lines, so producer and consumer don't false-share
        alignas(std::hardware_destructive_interference_size) std::atomic<std::size_t> readIdx_{ 0 };
        alignas(std::hardware_destructive_interference_size) std::atomic<std::size_t> writeIdx_{ 0 };
    };

} // namespace getcracked