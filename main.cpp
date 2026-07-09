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

    // Align fields to avoid false sharing
    alignas(hardware_destructive_interference_size) std::atomic<size_t> head{0};
    alignas(hardware_destructive_interference_size) std::atomic<size_t> tail{0};

public:
    explicit SpscRingbuffer(size_t size) : capacity(size) {
        buffer.resize(capacity);
    }

};
