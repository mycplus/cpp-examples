// spsc_ring.hpp - SpscRing<T, Capacity>: one producer thread and one consumer
// thread, no lock and no wait. head is the next write counter and tail is the
// next read counter. Both are free-running std::size_t values: they only grow
// and are masked with & (Capacity - 1) at the moment they index the array, so a
// wrapped ring costs one AND per access. At one increment per nanosecond a
// 64-bit counter needs about 584 years to wrap, so in practice neither counter
// wraps. The producer writes slots[head & mask],
// then release-stores head + 1; the consumer acquire-loads head, reads
// slots[tail & mask], then release-stores tail + 1. The release store publishes
// the slot write or the slot read that came before it, and the acquire load of
// the other counter orders everything that comes after it. The producer
// acquire-loads tail before a push and the consumer acquire-loads head before a
// pop, so a slot is never overwritten before the consumer read it and a value is
// never read before the producer wrote it. The two counters are each aligned to
// a 64-byte cache line, so the producer and the consumer write different lines
// and do not bounce one line between their caches. push returns false when full
// and pop returns std::nullopt when empty, both immediately.
#ifndef MYCPLUS_SPSC_RING_HPP
#define MYCPLUS_SPSC_RING_HPP

#include <array>
#include <atomic>
#include <cstddef>
#include <optional>
#include <utility>

// MSVC warns C4324 when the deliberate alignas(64) members pad the class. The
// padding is the point of the design, so the warning is silenced for this
// header only.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4324)
#endif

template <typename T, std::size_t Capacity>
class SpscRing {
    static_assert(Capacity > 0, "SpscRing capacity must be greater than zero");
    static_assert((Capacity & (Capacity - 1)) == 0,
                  "SpscRing capacity must be a power of two");
    static_assert(std::atomic<std::size_t>::is_always_lock_free,
                  "SpscRing needs a lock-free std::size_t atomic");

public:
    SpscRing() = default;

    // Copies value into the next free slot. Returns false, changes nothing and
    // does not wait when the ring is full.
    bool push(const T& value) { return write(value); }

    // Moves value into the next free slot; same full behaviour.
    bool push(T&& value) { return write(std::move(value)); }

    // Moves the oldest value out. Returns std::nullopt, changes nothing and
    // does not wait when the ring is empty.
    [[nodiscard]] std::optional<T> pop()
    {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        const std::size_t head = head_.load(std::memory_order_acquire);
        if (tail == head)
            return std::nullopt;
        std::optional<T> value(std::move(slots_[mask(tail)]));
        tail_.store(tail + 1, std::memory_order_release);
        return value;
    }

    // A snapshot of head - tail. It is exact while the other thread is idle and
    // may lag while both threads run, so never make a blocking decision from it:
    // let push and pop report full and empty.
    [[nodiscard]] std::size_t size() const noexcept
    {
        const std::size_t head = head_.load(std::memory_order_acquire);
        const std::size_t tail = tail_.load(std::memory_order_acquire);
        return head - tail;
    }

    [[nodiscard]] static constexpr std::size_t capacity() noexcept { return Capacity; }

private:
    template <typename Value>
    bool write(Value&& value)
    {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        // The acquire load pairs with the consumer's release store of tail, so
        // the slot at head & mask is free by the time it is written.
        const std::size_t tail = tail_.load(std::memory_order_acquire);
        if (head - tail >= Capacity)
            return false;
        slots_[mask(head)] = std::forward<Value>(value);
        // Publish the slot write; the consumer's acquire load of head sees it.
        head_.store(head + 1, std::memory_order_release);
        return true;
    }

    static constexpr std::size_t mask(std::size_t counter) noexcept
    {
        return counter & (Capacity - 1);
    }

    // The producer owns head_ and the consumer owns tail_. Each sits alone on a
    // 64-byte line, and the slots start on a line of their own.
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};
    alignas(64) std::array<T, Capacity> slots_{};
};

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

#endif
