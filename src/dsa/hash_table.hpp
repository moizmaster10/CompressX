#pragma once

// Complexity:
// - insert / find / erase: O(1) average, O(n) worst-case
// - rehash: O(n)
// - Space: O(n)

#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

namespace compressx::dsa {

template <typename K, typename V, typename Hash = std::hash<K>>
class HashTable {
public:
    explicit HashTable(std::size_t initial_buckets = 16) {
        std::size_t cap = 16;
        while (cap < initial_buckets) {
            cap *= 2;
        }
        slots_.resize(cap);
    }

    bool insert(const K& key, const V& value) {
        maybe_rehash();
        return insert_internal(key, value);
    }

    bool insert(K&& key, V&& value) {
        maybe_rehash();
        return insert_internal(std::move(key), std::move(value));
    }

    V* find(const K& key) {
        const std::size_t idx = probe_find(key);
        if (idx == npos_) return nullptr;
        return &slots_[idx].value;
    }

    const V* find(const K& key) const {
        const std::size_t idx = probe_find(key);
        if (idx == npos_) return nullptr;
        return &slots_[idx].value;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    bool erase(const K& key) {
        const std::size_t idx = probe_find(key);
        if (idx == npos_) return false;
        slots_[idx].state = State::Tombstone;
        --size_;
        return true;
    }

    V& operator[](const K& key) {
        maybe_rehash();
        const std::size_t mask = slots_.size() - 1;
        std::size_t idx = hasher_(key) & mask;
        std::size_t first_tombstone = npos_;

        while (true) {
            Slot& s = slots_[idx];
            if (s.state == State::Empty) {
                const std::size_t target = (first_tombstone != npos_) ? first_tombstone : idx;
                if (slots_[target].state == State::Empty) {
                    ++used_;
                }
                slots_[target].key = key;
                slots_[target].value = V{};
                slots_[target].state = State::Occupied;
                ++size_;
                return slots_[target].value;
            }
            if (s.state == State::Occupied && s.key == key) {
                return s.value;
            }
            if (s.state == State::Tombstone && first_tombstone == npos_) {
                first_tombstone = idx;
            }
            idx = (idx + 1) & mask;
        }
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    void clear() {
        for (auto& s : slots_) {
            s.state = State::Empty;
        }
        size_ = 0;
        used_ = 0;
    }

private:
    enum class State : unsigned char { Empty, Occupied, Tombstone };

    struct Slot {
        K key{};
        V value{};
        State state = State::Empty;
    };

    static constexpr std::size_t npos_ = static_cast<std::size_t>(-1);
    std::vector<Slot> slots_;
    std::size_t size_ = 0;
    std::size_t used_ = 0;
    Hash hasher_{};

    void maybe_rehash() {
        if ((used_ + 1) * 10 >= slots_.size() * 7) {
            rehash(slots_.size() * 2);
        }
    }

    void rehash(std::size_t new_cap) {
        std::vector<Slot> old = std::move(slots_);
        slots_.assign(new_cap, Slot{});
        size_ = 0;
        used_ = 0;
        for (auto& s : old) {
            if (s.state == State::Occupied) {
                insert_internal(std::move(s.key), std::move(s.value));
            }
        }
    }

    template <typename KK, typename VV>
    bool insert_internal(KK&& key, VV&& value) {
        const std::size_t mask = slots_.size() - 1;
        std::size_t idx = hasher_(key) & mask;
        std::size_t first_tombstone = npos_;

        while (true) {
            Slot& s = slots_[idx];
            if (s.state == State::Empty) {
                const std::size_t target = (first_tombstone != npos_) ? first_tombstone : idx;
                if (slots_[target].state == State::Empty) {
                    ++used_;
                }
                slots_[target].key = std::forward<KK>(key);
                slots_[target].value = std::forward<VV>(value);
                slots_[target].state = State::Occupied;
                ++size_;
                return true;
            }
            if (s.state == State::Occupied && s.key == key) {
                s.value = std::forward<VV>(value);
                return false;
            }
            if (s.state == State::Tombstone && first_tombstone == npos_) {
                first_tombstone = idx;
            }
            idx = (idx + 1) & mask;
        }
    }

    std::size_t probe_find(const K& key) const {
        const std::size_t mask = slots_.size() - 1;
        std::size_t idx = hasher_(key) & mask;
        for (std::size_t i = 0; i < slots_.size(); ++i) {
            const Slot& s = slots_[idx];
            if (s.state == State::Empty) {
                return npos_;
            }
            if (s.state == State::Occupied && s.key == key) {
                return idx;
            }
            idx = (idx + 1) & mask;
        }
        return npos_;
    }
};

} // namespace compressx::dsa
