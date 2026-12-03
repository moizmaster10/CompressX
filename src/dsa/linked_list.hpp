#pragma once

// Complexity:
// - push_front / push_back / pop_front / pop_back / erase(Node*): O(1)
// - front / back / size / empty: O(1)
// - clear / destructor: O(n)
// - Space: O(n)

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace compressx::dsa {

template <typename T>
class LinkedList {
public:
    struct Node {
        T value;
        Node* prev = nullptr;
        Node* next = nullptr;

        template <typename U>
        explicit Node(U&& v) : value(std::forward<U>(v)) {}
    };

    LinkedList() = default;

    ~LinkedList() { clear(); }

    LinkedList(const LinkedList& other) {
        for (Node* cur = other.head_; cur != nullptr; cur = cur->next) {
            push_back(cur->value);
        }
    }

    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            clear();
            for (Node* cur = other.head_; cur != nullptr; cur = cur->next) {
                push_back(cur->value);
            }
        }
        return *this;
    }

    LinkedList(LinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    LinkedList& operator=(LinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    Node* push_back(const T& value) {
        auto* node = new Node(value);
        link_back(node);
        return node;
    }

    Node* push_back(T&& value) {
        auto* node = new Node(std::move(value));
        link_back(node);
        return node;
    }

    Node* push_front(const T& value) {
        auto* node = new Node(value);
        link_front(node);
        return node;
    }

    Node* push_front(T&& value) {
        auto* node = new Node(std::move(value));
        link_front(node);
        return node;
    }

    void pop_front() {
        if (!head_) {
            throw std::out_of_range("LinkedList::pop_front on empty list");
        }
        erase(head_);
    }

    void pop_back() {
        if (!tail_) {
            throw std::out_of_range("LinkedList::pop_back on empty list");
        }
        erase(tail_);
    }

    void erase(Node* node) {
        if (!node) return;
        if (node->prev) {
            node->prev->next = node->next;
        } else {
            head_ = node->next;
        }
        if (node->next) {
            node->next->prev = node->prev;
        } else {
            tail_ = node->prev;
        }
        delete node;
        --size_;
    }

    T& front() {
        if (!head_) throw std::out_of_range("LinkedList::front on empty list");
        return head_->value;
    }

    const T& front() const {
        if (!head_) throw std::out_of_range("LinkedList::front on empty list");
        return head_->value;
    }

    T& back() {
        if (!tail_) throw std::out_of_range("LinkedList::back on empty list");
        return tail_->value;
    }

    const T& back() const {
        if (!tail_) throw std::out_of_range("LinkedList::back on empty list");
        return tail_->value;
    }

    Node* head() noexcept { return head_; }
    const Node* head() const noexcept { return head_; }
    Node* tail() noexcept { return tail_; }
    const Node* tail() const noexcept { return tail_; }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }

    void clear() noexcept {
        Node* cur = head_;
        while (cur) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

    void link_back(Node* node) noexcept {
        node->prev = tail_;
        node->next = nullptr;
        if (tail_) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
    }

    void link_front(Node* node) noexcept {
        node->prev = nullptr;
        node->next = head_;
        if (head_) {
            head_->prev = node;
        } else {
            tail_ = node;
        }
        head_ = node;
        ++size_;
    }
};

} // namespace compressx::dsa
