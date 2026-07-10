#include <vector>
#include <atomic>

// Fallback to 64 bytes if the compiler refuses to define it
#ifdef __cpp_lib_hardware_interference_size
    using std::hardware_destructive_interference_size;
#else
constexpr size_t hardware_destructive_interference_size = 64;
#endif

template <typename T>
class SpscRingbuffer {
private:
    std::vector<T> buffer;
    const size_t capacity;
    const size_t mask;

    // Align fields to avoid false sharing
    alignas(hardware_destructive_interference_size) std::atomic<size_t> head{0};
    alignas(hardware_destructive_interference_size) std::atomic<size_t> tail{0};

public:
    explicit SpscRingbuffer(size_t size)
        : capacity(size), mask(size - 1) {
        // Capacity must be a power of 2 for the mask to work
        if ((size & (size - 1)) != 0) {
            throw std::invalid_argument("Capacity must be a power of 2");
        }
        buffer.resize(capacity);
    }

    bool push(const T& item) {
        const size_t current_tail = tail.load(std::memory_order_relaxed);
        const size_t current_head = head.load(std::memory_order_acquire);  // Acquire consumer's progress

        // Check if buffer is full
        if (((current_tail + 1) & mask) == current_head) {
            return false; // Buffer full
        }

        buffer[current_tail] = item;

        // Make the written data visible to the consumer thread
        tail.store(((current_tail + 1) & mask), std::memory_order_release);
        return true;
    }

    bool pop(T& value) {
        const size_t current_head = head.load(std::memory_order_relaxed);
        const size_t current_tail = tail.load(std::memory_order_relaxed);

        if (current_head == current_tail) {
            return false;
        }

        value = buffer[current_head];

        head.store((current_head + 1) & mask, std::memory_order_relaxed);
        return true;
    }
};
