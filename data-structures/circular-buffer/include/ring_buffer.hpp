// ring_buffer.hpp - RingBuffer<T, Capacity>: a fixed-capacity FIFO over a
// std::array. Capacity is a compile-time power of two, so the index wraps with
// index & (Capacity - 1) instead of %: one AND, no division. A separate count
// settles the full/empty question: head is the next write slot, tail is the
// next read slot, and count says how many values are stored, so empty means
// count == 0 and full means count == Capacity and neither state is inferred
// from a head/tail comparison. push returns false when the ring is full and pop
// returns std::nullopt when it is empty; front and back return a copy of the
// oldest and newest value, or std::nullopt when the ring is empty. Nothing is
// allocated after the object is constructed.
#ifndef MYCPLUS_RING_BUFFER_HPP
#define MYCPLUS_RING_BUFFER_HPP

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

template <typename T, std::size_t Capacity>
class RingBuffer {
    // Capacity 0 would make the mask wrap to SIZE_MAX and index nothing, so it
    // is rejected at compile time along with every non-power-of-two capacity.
    static_assert(Capacity > 0, "RingBuffer capacity must be greater than zero");
    static_assert((Capacity & (Capacity - 1)) == 0,
                  "RingBuffer capacity must be a power of two");

public:
    RingBuffer() = default;

    // Appends at head. Returns false and changes nothing when the ring is full.
    bool push(const T& value)
    {
        if (full())
            return false;
        slots_[mask(head_)] = value;
        head_ = next(head_);
        ++count_;
        return true;
    }

    bool push(T&& value)
    {
        if (full())
            return false;
        slots_[mask(head_)] = std::move(value);
        head_ = next(head_);
        ++count_;
        return true;
    }

    // Removes and returns the oldest value, or std::nullopt when the ring is
    // empty.
    [[nodiscard]] std::optional<T> pop()
    {
        if (empty())
            return std::nullopt;
        std::optional<T> value(std::move(slots_[mask(tail_)]));
        tail_ = next(tail_);
        --count_;
        return value;
    }

    // The oldest and newest stored values, or std::nullopt when the ring is
    // empty. Both return copies, so T must be copyable for these two calls.
    [[nodiscard]] std::optional<T> front() const
    {
        if (empty())
            return std::nullopt;
        return slots_[mask(tail_)];
    }

    [[nodiscard]] std::optional<T> back() const
    {
        if (empty())
            return std::nullopt;
        // head is the next write slot, so the newest value is one step back.
        return slots_[mask(head_ + Capacity - 1)];
    }

    // The maintained count and the compile-time capacity.
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    [[nodiscard]] static constexpr std::size_t capacity() noexcept { return Capacity; }
    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    [[nodiscard]] bool full() const noexcept { return count_ == Capacity; }

    // Drops every value and points head and tail at slot 0 again.
    void clear() noexcept
    {
        head_ = 0;
        tail_ = 0;
        count_ = 0;
    }

private:
    // The mask is Capacity - 1, and every index is masked when it touches the
    // array, never when it is compared.
    static constexpr std::size_t mask(std::size_t index) noexcept
    {
        return index & (Capacity - 1);
    }

    static constexpr std::size_t next(std::size_t index) noexcept
    {
        return (index + 1) & (Capacity - 1);
    }

    std::array<T, Capacity> slots_{};
    std::size_t head_ = 0;   // next write slot, already wrapped
    std::size_t tail_ = 0;   // next read slot, already wrapped
    std::size_t count_ = 0;  // number of stored values
};

#endif
