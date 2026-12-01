// circular_list.hpp - CircularList<T>: a circular doubly linked list with one
// sentinel node. The sentinel is never a stored value: when the list is empty
// sentinel.next and sentinel.prev point at the sentinel, and otherwise they
// point at the first and the last node. Every node holds value, prev and next,
// and the class keeps the count instead of walking to get it. find() returns an
// iterator handle, so remove_node() unlinks a node in O(1) without searching.
// The sentinel removes the head, tail and single-node cases: attach_before() and
// detach() are four pointer writes each and check nothing. rotate_left() splices
// the first k nodes behind the last in O(k) steps. The class owns its nodes and
// frees them iteratively, so a long list is destroyed without recursion, and
// copies are deep.
#ifndef MYCPLUS_CIRCULAR_LIST_HPP
#define MYCPLUS_CIRCULAR_LIST_HPP

#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class CircularList {
private:
    // The two links of a node. The sentinel is a Link and not a Node: it never
    // holds a value, so T does not have to be default constructible.
    struct Link {
        Link* prev = nullptr;
        Link* next = nullptr;
    };

    struct Node : Link {
        explicit Node(const T& value_in) : value(value_in) {}
        T value;
    };

public:
    // The handle find() returns and remove_node() takes: a node pointer behind a
    // bidirectional iterator. begin() and end() walk the stored values, and
    // because the ring is circular incrementing end() wraps to begin() while
    // decrementing begin() wraps to end().
    class Iterator {
        friend class CircularList;

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator() noexcept = default;

        T& operator*() const { return static_cast<Node*>(link_)->value; }
        T* operator->() const { return &static_cast<Node*>(link_)->value; }

        Iterator& operator++() noexcept
        {
            link_ = link_->next;
            return *this;
        }

        Iterator operator++(int) noexcept
        {
            Iterator copy = *this;
            link_ = link_->next;
            return copy;
        }

        Iterator& operator--() noexcept
        {
            link_ = link_->prev;
            return *this;
        }

        Iterator operator--(int) noexcept
        {
            Iterator copy = *this;
            link_ = link_->prev;
            return copy;
        }

        friend bool operator==(const Iterator& left, const Iterator& right) noexcept
        {
            return left.link_ == right.link_;
        }

        friend bool operator!=(const Iterator& left, const Iterator& right) noexcept
        {
            return left.link_ != right.link_;
        }

    private:
        explicit Iterator(Link* link) noexcept : link_(link) {}

        Link* link_ = nullptr;
    };

    using iterator = Iterator;

    // An empty ring: both sentinel links point back at the sentinel.
    CircularList() noexcept
    {
        sentinel_.prev = &sentinel_;
        sentinel_.next = &sentinel_;
    }

    ~CircularList() { clear(); }

    CircularList(const CircularList& other) : CircularList() { copy_nodes(other); }

    CircularList& operator=(const CircularList& other)
    {
        if (this != &other) {
            clear();
            copy_nodes(other);
        }
        return *this;
    }

    CircularList(CircularList&& other) noexcept : CircularList()
    {
        move_nodes(other);
    }

    CircularList& operator=(CircularList&& other) noexcept
    {
        if (this != &other) {
            clear();
            move_nodes(other);
        }
        return *this;
    }

    // Appending and prepending have no missing-node case: the sentinel is
    // always there, so neither operation checks a head or a tail pointer.
    void push_back(const T& value) { attach_before(&sentinel_, new Node(value)); ++size_; }
    void push_front(const T& value) { attach_before(sentinel_.next, new Node(value)); ++size_; }

    // The first and the last value. Both throw std::out_of_range when the list
    // is empty rather than reading the sentinel.
    [[nodiscard]] const T& front() const
    {
        require_non_empty("front");
        return static_cast<const Node*>(sentinel_.next)->value;
    }

    [[nodiscard]] const T& back() const
    {
        require_non_empty("back");
        return static_cast<const Node*>(sentinel_.prev)->value;
    }

    // Removes and returns the first or the last value, throwing std::out_of_range
    // when the list is empty.
    T pop_front()
    {
        require_non_empty("pop_front");
        Node* node = static_cast<Node*>(sentinel_.next);
        detach(node);
        --size_;
        T value = std::move(node->value);
        delete node;
        return value;
    }

    T pop_back()
    {
        require_non_empty("pop_back");
        Node* node = static_cast<Node*>(sentinel_.prev);
        detach(node);
        --size_;
        T value = std::move(node->value);
        delete node;
        return value;
    }

    // Inserts new_value before or after the first node holding value. Returns
    // false and changes nothing when value is absent.
    bool insert_before(const T& value, const T& new_value)
    {
        const iterator position = find(value);
        if (position == end())
            return false;
        attach_before(position.link_, new Node(new_value));
        ++size_;
        return true;
    }

    bool insert_after(const T& value, const T& new_value)
    {
        const iterator position = find(value);
        if (position == end())
            return false;
        attach_before(position.link_->next, new Node(new_value));
        ++size_;
        return true;
    }

    // The first node holding value, or end() when the value is absent.
    [[nodiscard]] iterator find(const T& value)
    {
        for (Link* link = sentinel_.next; link != &sentinel_; link = link->next)
            if (static_cast<Node*>(link)->value == value)
                return Iterator(link);
        return end();
    }

    // Removes the first node holding value. Returns false when it is absent.
    bool remove(const T& value)
    {
        const iterator position = find(value);
        return position != end() && remove_node(position);
    }

    // Removes the node the handle points at in O(1), without searching, because
    // the node already knows both of its neighbours. Returns false for end().
    // A handle whose node has already been removed is invalid input, as the
    // contract says: a handle stops being valid when its node is removed.
    bool remove_node(iterator position) noexcept
    {
        if (position == end())
            return false;
        Link* link = position.link_;
        detach(link);
        delete static_cast<Node*>(link);
        --size_;
        return true;
    }

    // Moves the first k values to the end in O(k) steps. k == 0 and every
    // multiple of size() leave the list unchanged, and an empty list ignores k.
    void rotate_left(std::size_t k)
    {
        if (size_ == 0)
            return;
        k %= size_;
        if (k == 0)
            return;
        Link* block_first = sentinel_.next;
        Link* block_last = block_first;
        for (std::size_t step = 1; step < k; ++step)
            block_last = block_last->next;
        Link* rest_first = block_last->next;
        Link* old_last = sentinel_.prev;
        // Unplug the block from the front, then plug it behind the old last
        // node. The sentinel's links are the only ones that move.
        sentinel_.next = rest_first;
        rest_first->prev = &sentinel_;
        old_last->next = block_first;
        block_first->prev = old_last;
        block_last->next = &sentinel_;
        sentinel_.prev = block_last;
    }

    // The values from first to last, and from last to first. The reverse walk
    // follows prev, so it does not build the forward order and reverse it.
    [[nodiscard]] std::vector<T> forward() const
    {
        std::vector<T> values;
        values.reserve(size_);
        for (const Link* link = sentinel_.next; link != &sentinel_; link = link->next)
            values.push_back(static_cast<const Node*>(link)->value);
        return values;
    }

    [[nodiscard]] std::vector<T> reverse() const
    {
        std::vector<T> values;
        values.reserve(size_);
        for (const Link* link = sentinel_.prev; link != &sentinel_; link = link->prev)
            values.push_back(static_cast<const Node*>(link)->value);
        return values;
    }

    // The maintained count, never a walk.
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    // The handle at the first stored value, and the sentinel as one past the
    // last. Both are O(1).
    [[nodiscard]] iterator begin() noexcept { return Iterator(sentinel_.next); }
    [[nodiscard]] iterator end() noexcept { return Iterator(&sentinel_); }

    // Frees every node and leaves the empty ring. Iterative, so a list of a
    // million nodes is destroyed without one stack frame per node.
    void clear() noexcept
    {
        Link* link = sentinel_.next;
        while (link != &sentinel_) {
            Link* next = link->next;
            delete static_cast<Node*>(link);
            link = next;
        }
        sentinel_.next = &sentinel_;
        sentinel_.prev = &sentinel_;
        size_ = 0;
    }

private:
    // Inserts node before position: four pointer writes, no null check.
    static void attach_before(Link* position, Link* node) noexcept
    {
        node->prev = position->prev;
        node->next = position;
        position->prev->next = node;
        position->prev = node;
    }

    // Unlinks node from its two neighbours. The sentinel guarantees that both
    // neighbours exist, so there is no head, tail or single-node case.
    static void detach(Link* node) noexcept
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    void require_non_empty(const char* operation) const
    {
        if (size_ == 0)
            throw std::out_of_range(std::string("CircularList::") + operation +
                                    " on an empty list");
    }

    void copy_nodes(const CircularList& other)
    {
        for (const Link* link = other.sentinel_.next; link != &other.sentinel_;
             link = link->next)
            push_back(static_cast<const Node*>(link)->value);
    }

    // Takes over the other list's nodes and leaves it empty, in constant time.
    void move_nodes(CircularList& other) noexcept
    {
        if (other.size_ == 0)
            return;
        sentinel_.next = other.sentinel_.next;
        sentinel_.prev = other.sentinel_.prev;
        sentinel_.next->prev = &sentinel_;
        sentinel_.prev->next = &sentinel_;
        size_ = other.size_;
        other.sentinel_.next = &other.sentinel_;
        other.sentinel_.prev = &other.sentinel_;
        other.size_ = 0;
    }

    Link sentinel_;
    std::size_t size_ = 0;
};

#endif
