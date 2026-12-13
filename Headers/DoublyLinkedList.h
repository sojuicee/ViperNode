#pragma once
#include <cassert>
#include <cstddef>
#include <iterator>

// Owns its nodes. Copying is disabled to prevent accidental shallow copies.
template<class T>
class DoublyLinkedList {
    struct Node {
        T value;
        Node* prev = nullptr;
        Node* next = nullptr;
    };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
public:
    class const_iterator {
        const Node* node_ = nullptr;
        explicit const_iterator(const Node* node) noexcept : node_(node) {}
        friend class DoublyLinkedList;
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;
        const_iterator() = default;
        reference operator*() const noexcept { return node_->value; }
        pointer operator->() const noexcept { return &node_->value; }
        const_iterator& operator++() noexcept { node_ = node_->next; return *this; }
        const_iterator operator++(int) noexcept { auto old = *this; ++*this; return old; }
        bool operator==(const const_iterator& other) const noexcept { return node_ == other.node_; }
        bool operator!=(const const_iterator& other) const noexcept { return !(*this == other); }
    };
    DoublyLinkedList() = default;
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    const T& front() const noexcept { assert(head_); return head_->value; }
    const T& back() const noexcept { assert(tail_); return tail_->value; }
    T& front() noexcept { assert(head_); return head_->value; }
    T& back() noexcept { assert(tail_); return tail_->value; }
    const_iterator begin() const noexcept { return const_iterator(head_); }
    const_iterator end() const noexcept { return const_iterator(nullptr); }
    void push_front(const T& value) {
        auto* node = new Node{value, nullptr, head_};
        if (head_) head_->prev = node;
        else tail_ = node;
        head_ = node;
        ++size_;
    }
    void push_back(const T& value) {
        auto* node = new Node{value, tail_, nullptr};
        if (tail_) tail_->next = node;
        else head_ = node;
        tail_ = node;
        ++size_;
    }
    void pop_front() noexcept {
        assert(head_);
        auto* old = head_;
        head_ = old->next;
        if (head_) head_->prev = nullptr;
        else tail_ = nullptr;
        delete old;
        --size_;
    }
    void clear() noexcept { while (head_) pop_front(); }
    // Reuse the existing tail node instead of allocating or traversing the list.
    void moveBackToFront() noexcept {
        if (size_ < 2) return;
        auto* node = tail_;
        tail_ = node->prev;
        tail_->next = nullptr;
        node->prev = nullptr;
        node->next = head_;
        head_->prev = node;
        head_ = node;
    }
    void moveFrontToBack() noexcept {
        if (size_ < 2) return;
        auto* node = head_;
        head_ = node->next;
        head_->prev = nullptr;
        node->next = nullptr;
        node->prev = tail_;
        tail_->next = node;
        tail_ = node;
    }
};
