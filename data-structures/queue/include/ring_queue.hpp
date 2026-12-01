// ring_queue.hpp - a fixed-capacity FIFO queue in a circular array. The
// capacity is the number of slots, not one less, and push returns false when
// every slot is full.
#ifndef MYCPLUS_RING_QUEUE_HPP
#define MYCPLUS_RING_QUEUE_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class RingQueue {
public:
    explicit RingQueue(std::size_t capacity) : slots_(capacity) {}

    RingQueue(const RingQueue&) = default;
    RingQueue& operator=(const RingQueue&) = default;

    // A moved-from ring is left empty with capacity 0, so it reports full and
    // refuses pushes instead of keeping a stale count over an empty vector.
    RingQueue(RingQueue&& other) noexcept
        : slots_(std::exchange(other.slots_, {})),
          head_(std::exchange(other.head_, 0)),
          count_(std::exchange(other.count_, 0)) {}

    RingQueue& operator=(RingQueue&& other) noexcept
    {
        if (this != &other) {
            slots_ = std::exchange(other.slots_, {});
            head_ = std::exchange(other.head_, 0);
            count_ = std::exchange(other.count_, 0);
        }
        return *this;
    }

    bool push(const T& value)
    {
        if (full())
            return false;
        slots_[slot(count_)] = value;
        ++count_;
        return true;
    }

    bool push(T&& value)
    {
        if (full())
            return false;
        slots_[slot(count_)] = std::move(value);
        ++count_;
        return true;
    }

    T pop()
    {
        require_non_empty("pop");
        T value = std::move(slots_[head_]);
        head_ = (head_ + 1) % slots_.size();
        --count_;
        return value;
    }

    T& front()             { require_non_empty("front"); return slots_[head_]; }
    const T& front() const { require_non_empty("front"); return slots_[head_]; }

    // Moves the oldest element into out. Returns false and leaves out untouched
    // when the queue is empty.
    bool try_pop(T& out)
    {
        if (count_ == 0)
            return false;
        out = std::move(slots_[head_]);
        head_ = (head_ + 1) % slots_.size();
        --count_;
        return true;
    }

    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    [[nodiscard]] bool full() const noexcept { return count_ == slots_.size(); }
    std::size_t size() const noexcept { return count_; }
    std::size_t capacity() const noexcept { return slots_.size(); }

private:
    std::size_t slot(std::size_t offset) const noexcept
    {
        return (head_ + offset) % slots_.size();
    }

    void require_non_empty(const char* op) const
    {
        if (count_ == 0)
            throw std::out_of_range(std::string("RingQueue::") + op +
                                    " on an empty queue");
    }

    std::vector<T> slots_;    // exactly capacity() default-constructed slots
    std::size_t head_ = 0;    // index of the oldest element
    std::size_t count_ = 0;   // number of stored elements
};

#endif
