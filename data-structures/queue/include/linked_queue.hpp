// linked_queue.hpp - a FIFO queue built on a singly linked list of
// std::unique_ptr-owned nodes, with head and tail pointers and an iterative
// destructor and clear().
#ifndef MYCPLUS_LINKED_QUEUE_HPP
#define MYCPLUS_LINKED_QUEUE_HPP

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

template <typename T>
class LinkedQueue {
    struct Node {
        explicit Node(T v) : value(std::move(v)) {}
        T value;
        std::unique_ptr<Node> next;
    };

public:
    LinkedQueue() = default;
    ~LinkedQueue() { clear(); }

    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    LinkedQueue(LinkedQueue&& other) noexcept
        : head_(std::move(other.head_)),
          tail_(std::exchange(other.tail_, nullptr)),
          size_(std::exchange(other.size_, 0)) {}

    LinkedQueue& operator=(LinkedQueue&& other) noexcept
    {
        if (this != &other) {
            clear();                  // not head_ = ...: that would recurse
            head_ = std::move(other.head_);
            tail_ = std::exchange(other.tail_, nullptr);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    void push(const T& value) { append(std::make_unique<Node>(value)); }
    void push(T&& value) { append(std::make_unique<Node>(std::move(value))); }

    T pop()
    {
        require_non_empty("pop");
        T value = std::move(head_->value);
        unlink_head();
        return value;
    }

    T& front()             { require_non_empty("front"); return head_->value; }
    const T& front() const { require_non_empty("front"); return head_->value; }

    // Moves the oldest element into out. Returns false and leaves out untouched
    // when the queue is empty.
    bool try_pop(T& out)
    {
        if (!head_)
            return false;
        out = std::move(head_->value);
        unlink_head();
        return true;
    }

    [[nodiscard]] bool empty() const noexcept { return !head_; }
    std::size_t size() const noexcept { return size_; }

    // Unlinks one node at a time, so destroying a long queue does not recurse
    // once per node.
    void clear() noexcept
    {
        while (head_)
            head_ = std::move(head_->next);
        tail_ = nullptr;
        size_ = 0;
    }

private:
    void append(std::unique_ptr<Node> node) noexcept
    {
        Node* raw = node.get();
        if (tail_)
            tail_->next = std::move(node);
        else
            head_ = std::move(node);
        tail_ = raw;
        ++size_;
    }

    void unlink_head() noexcept
    {
        head_ = std::move(head_->next);
        if (!head_)
            tail_ = nullptr;
        --size_;
    }

    void require_non_empty(const char* op) const
    {
        if (!head_)
            throw std::out_of_range(std::string("LinkedQueue::") + op +
                                    " on an empty queue");
    }

    std::unique_ptr<Node> head_;   // owns the whole chain
    Node* tail_ = nullptr;         // non-owning; points at the last node
    std::size_t size_ = 0;
};

#endif
