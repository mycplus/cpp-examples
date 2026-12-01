// array_queue.hpp - a growable FIFO queue in a circular array: a head index
// plus a count, and the buffer doubles when it fills.
#ifndef MYCPLUS_ARRAY_QUEUE_HPP
#define MYCPLUS_ARRAY_QUEUE_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class ArrayQueue {
public:
    ArrayQueue() : buffer_(kInitialCapacity) {}

    ArrayQueue(const ArrayQueue&) = default;
    ArrayQueue& operator=(const ArrayQueue&) = default;

    // A moved-from queue is left empty and usable. The implicit move would
    // empty the vector but keep the old count, so empty() would lie.
    ArrayQueue(ArrayQueue&& other) noexcept
        : buffer_(std::exchange(other.buffer_, {})),
          head_(std::exchange(other.head_, 0)),
          count_(std::exchange(other.count_, 0)) {}

    ArrayQueue& operator=(ArrayQueue&& other) noexcept
    {
        if (this != &other) {
            buffer_ = std::exchange(other.buffer_, {});
            head_ = std::exchange(other.head_, 0);
            count_ = std::exchange(other.count_, 0);
        }
        return *this;
    }

    void push(const T& value)
    {
        ensure_room();
        buffer_[slot(count_)] = value;
        ++count_;
    }

    void push(T&& value)
    {
        ensure_room();
        buffer_[slot(count_)] = std::move(value);
        ++count_;
    }

    T pop()
    {
        require_non_empty("pop");
        T value = std::move(buffer_[head_]);
        head_ = (head_ + 1) % buffer_.size();
        --count_;
        return value;
    }

    T& front()             { require_non_empty("front"); return buffer_[head_]; }
    const T& front() const { require_non_empty("front"); return buffer_[head_]; }

    // Moves the oldest element into out. Returns false and leaves out untouched
    // when the queue is empty.
    bool try_pop(T& out)
    {
        if (count_ == 0)
            return false;
        out = std::move(buffer_[head_]);
        head_ = (head_ + 1) % buffer_.size();
        --count_;
        return true;
    }

    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    std::size_t size() const noexcept { return count_; }

    void clear()
    {
        for (std::size_t i = 0; i < count_; ++i)
            buffer_[slot(i)] = T{};
        head_ = 0;
        count_ = 0;
    }

private:
    // The buffer holds default-constructed slots, and size() is the capacity.
    static constexpr std::size_t kInitialCapacity = 4;

    std::size_t slot(std::size_t offset) const noexcept
    {
        return (head_ + offset) % buffer_.size();
    }

    void ensure_room()
    {
        if (count_ < buffer_.size())
            return;
        const std::size_t new_capacity =
            buffer_.empty() ? kInitialCapacity : buffer_.size() * 2;
        std::vector<T> grown(new_capacity);
        for (std::size_t i = 0; i < count_; ++i)
            grown[i] = std::move(buffer_[slot(i)]);
        buffer_ = std::move(grown);
        head_ = 0;
    }

    void require_non_empty(const char* op) const
    {
        if (count_ == 0)
            throw std::out_of_range(std::string("ArrayQueue::") + op +
                                    " on an empty queue");
    }

    std::vector<T> buffer_;   // slots, not elements: size() is the capacity
    std::size_t head_ = 0;    // index of the oldest element
    std::size_t count_ = 0;   // number of stored elements
};

#endif
