// priority_queue.hpp - PriorityQueue<T, Compare = std::less<T>>: a binary
// min-heap stored in a 0-based std::vector. A smaller priority is a higher
// priority, so Compare is the ordering that puts the smallest value on top and
// std::less is the default; std::greater turns the queue into a max-heap.
// push() returns a stable handle that stays valid until its element is popped.
// Handles are never reused, so a handle whose element is gone stays dead and
// change_priority() rejects it instead of moving some other element.
// Next to the heap array there is a parallel array with the handle of each heap
// position and a position map from a handle to its index, so
// change_priority() repairs the heap in O(log n) without searching for the
// element: the decrease-key operation that std::priority_queue omits, in both
// directions. Absent results are std::optional. Equal priorities are allowed
// and their order is unspecified. The storage is std::vector, so the destructor
// only has to free it.
#ifndef MYCPLUS_PRIORITY_QUEUE_HPP
#define MYCPLUS_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

template <typename T, typename Compare = std::less<T>>
class PriorityQueue {
public:
    using value_type = T;
    using size_type = std::size_t;
    // A handle is an index into the position map. Handles are issued in
    // increasing order and never reused, so a dead handle can always be told
    // apart from a live one.
    using handle_type = std::size_t;

    PriorityQueue() = default;
    explicit PriorityQueue(Compare compare) : comp_(std::move(compare)) {}

    // Inserts priority and returns its handle. The handle stays valid until the
    // element is popped, and change_priority() is the only way to reach the
    // element without searching for it.
    handle_type push(T priority)
    {
        const handle_type handle = acquire_handle();
        priorities_.push_back(std::move(priority));
        handles_.push_back(handle);
        positions_[handle] = priorities_.size() - 1;
        sift_up(priorities_.size() - 1);
        return handle;
    }

    // The smallest priority, or std::nullopt when the queue is empty.
    [[nodiscard]] std::optional<T> peek() const
    {
        if (priorities_.empty())
            return std::nullopt;
        return priorities_.front();
    }

    // Removes and returns the smallest priority, or std::nullopt when empty.
    // The removed element's handle is invalid afterwards.
    std::optional<T> pop()
    {
        if (priorities_.empty())
            return std::nullopt;
        const handle_type top = handles_.front();
        std::optional<T> value(std::move(priorities_.front()));
        positions_[top] = npos;

        // The last element moves into the root and sifts down from there.
        T last = std::move(priorities_.back());
        const handle_type last_handle = handles_.back();
        priorities_.pop_back();
        handles_.pop_back();
        if (!priorities_.empty()) {
            priorities_.front() = std::move(last);
            handles_.front() = last_handle;
            positions_[last_handle] = 0;
            sift_down(0);
        }
        return value;
    }

    // Moves the element named by handle to new_priority and repairs the heap in
    // O(log n), toward the root or toward the leaves as needed. Returns false
    // for a handle that is not live, which is out of range, already popped or
    // discarded by heapify(), and leaves the queue unchanged.
    bool change_priority(handle_type handle, T priority)
    {
        if (handle >= positions_.size() || positions_[handle] == npos)
            return false;
        const size_type position = positions_[handle];
        priorities_[position] = std::move(priority);
        if (position > 0 &&
            comp_(priorities_[position], priorities_[(position - 1) / 2]))
            sift_up(position);
        else
            sift_down(position);
        return true;
    }

    // Builds the heap from priorities in O(n) by repairing down from the last
    // parent. The queue's previous contents are discarded and their handles go
    // dead. priorities[i] gets the handle first + i, where first is the value
    // returned, so the new handles never collide with the old ones.
    handle_type heapify(const std::vector<T>& priorities)
    {
        for (const handle_type handle : handles_)
            positions_[handle] = npos;
        const handle_type first = positions_.size();
        priorities_ = priorities;
        handles_.resize(priorities_.size());
        positions_.resize(first + priorities_.size(), npos);
        for (size_type position = 0; position < handles_.size(); ++position) {
            handles_[position] = first + position;
            positions_[first + position] = position;
        }
        for (size_type position = priorities_.size() / 2; position > 0;) {
            --position;
            sift_down(position);
        }
        return first;
    }

    // Checks the heap property and the index map: every heap position names the
    // handle that is mapped back to it, every other handle is dead, and no parent
    // compares after its children. The tests call this after churn; the queue's
    // own operations do not.
    [[nodiscard]] bool valid() const
    {
        if (priorities_.size() != handles_.size())
            return false;
        size_type live = 0;
        for (const size_type position : positions_)
            if (position != npos)
                ++live;
        if (live != priorities_.size())
            return false;
        for (size_type position = 0; position < priorities_.size(); ++position) {
            const handle_type handle = handles_[position];
            if (handle >= positions_.size() || positions_[handle] != position)
                return false;
            if (position > 0 &&
                comp_(priorities_[position], priorities_[(position - 1) / 2]))
                return false;
        }
        return true;
    }

    [[nodiscard]] size_type size() const noexcept { return priorities_.size(); }
    [[nodiscard]] bool empty() const noexcept { return priorities_.empty(); }

private:
    static constexpr size_type npos = static_cast<size_type>(-1);

    // Issues the next handle. The position map grows by one entry per push over
    // the queue's lifetime, the price of never reusing a handle.
    handle_type acquire_handle()
    {
        positions_.push_back(npos);
        return positions_.size() - 1;
    }

    // Moves the element at position toward the root until its parent compares
    // before it. The element travels as a hole; both arrays and the position
    // map follow every move.
    void sift_up(size_type position)
    {
        T priority = std::move(priorities_[position]);
        const handle_type handle = handles_[position];
        while (position > 0) {
            const size_type parent = (position - 1) / 2;
            if (!comp_(priority, priorities_[parent]))
                break;
            priorities_[position] = std::move(priorities_[parent]);
            handles_[position] = handles_[parent];
            positions_[handles_[position]] = position;
            position = parent;
        }
        priorities_[position] = std::move(priority);
        handles_[position] = handle;
        positions_[handle] = position;
    }

    // Moves the element at position toward the leaves, always through the
    // higher-priority child.
    void sift_down(size_type position)
    {
        T priority = std::move(priorities_[position]);
        const handle_type handle = handles_[position];
        for (;;) {
            size_type child = position * 2 + 1;
            if (child >= priorities_.size())
                break;
            if (child + 1 < priorities_.size() &&
                comp_(priorities_[child + 1], priorities_[child]))
                ++child;
            if (!comp_(priorities_[child], priority))
                break;
            priorities_[position] = std::move(priorities_[child]);
            handles_[position] = handles_[child];
            positions_[handles_[position]] = position;
            position = child;
        }
        priorities_[position] = std::move(priority);
        handles_[position] = handle;
        positions_[handle] = position;
    }

    std::vector<T> priorities_;             // the heap array, 0-based
    std::vector<handle_type> handles_;      // handle of each heap position
    std::vector<size_type> positions_;      // heap position of each handle
    Compare comp_;
};

#endif
