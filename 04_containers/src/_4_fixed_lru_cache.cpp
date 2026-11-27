// 04_containers / _4_fixed_lru_cache
// Java equivalent: map/LRUCache.java (LinkedHashMap with accessOrder=true)
//
// Same behaviour as the Java version, but with a fixed number of slots and
// an intrusive doubly-linked list over array indices instead of heap nodes.
// Use case: caching recently used flash pages, sensor calibration entries,
// DNS lookups on a connected device...

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>

#include "emb/check.hpp"

template <typename K, typename V, std::size_t N>
class LruCache {
    static constexpr int16_t kNone = -1;

public:
    std::optional<V> get(const K& key) {
        const int16_t i = find(key);
        if (i == kNone) {
            return std::nullopt;
        }
        // >>> SOLUTION: on hit, move entry to the front (most recently used)
        move_to_front(i);
        // <<< SOLUTION
        return slots_[idx(i)].value;
    }

    void put(const K& key, const V& value) {
        int16_t i = find(key);
        if (i == kNone) {
            // >>> SOLUTION: use a free slot if any, otherwise evict the tail (LRU)
            if (used_ < N) {
                i = static_cast<int16_t>(used_++);
            } else {
                i = tail_;
                unlink(i);
            }
            slots_[idx(i)].key = key;
            link_front(i);
            // <<< SOLUTION
        } else {
            move_to_front(i);
        }
        slots_[idx(i)].value = value;
    }

    // Walk from most- to least-recently used (like printing the Java map in reverse).
    template <typename Fn>
    void for_each_mru(Fn fn) const {
        for (int16_t i = head_; i != kNone; i = slots_[idx(i)].next) {
            fn(slots_[idx(i)].key, slots_[idx(i)].value);
        }
    }

    std::size_t size() const { return used_; }

private:
    struct Slot {
        K key{};
        V value{};
        int16_t prev = kNone;
        int16_t next = kNone;
    };

    static std::size_t idx(int16_t i) { return static_cast<std::size_t>(i); }

    int16_t find(const K& key) const {
        for (int16_t i = head_; i != kNone; i = slots_[idx(i)].next) {
            if (slots_[idx(i)].key == key) {
                return i;
            }
        }
        return kNone;
    }

    void unlink(int16_t i) {
        Slot& s = slots_[idx(i)];
        if (s.prev != kNone) { slots_[idx(s.prev)].next = s.next; } else { head_ = s.next; }
        if (s.next != kNone) { slots_[idx(s.next)].prev = s.prev; } else { tail_ = s.prev; }
        s.prev = s.next = kNone;
    }

    void link_front(int16_t i) {
        Slot& s = slots_[idx(i)];
        s.prev = kNone;
        s.next = head_;
        if (head_ != kNone) { slots_[idx(head_)].prev = i; }
        head_ = i;
        if (tail_ == kNone) { tail_ = i; }
    }

    void move_to_front(int16_t i) {
        if (i != head_) {
            unlink(i);
            link_front(i);
        }
    }

    std::array<Slot, N> slots_{};
    int16_t head_ = kNone;  // most recently used
    int16_t tail_ = kNone;  // least recently used
    std::size_t used_ = 0;
};

// Small fixed-length key type (std::string would allocate).
struct Key {
    char text[12]{};
    Key() = default;
    Key(const char* s) { std::strncpy(text, s, sizeof(text) - 1); }  // NOLINT: implicit on purpose
    bool operator==(const Key& o) const { return std::strcmp(text, o.text) == 0; }
};

int main() {
    // Same scenario as LRUCache.java
    LruCache<Key, int, 3> fruits;
    fruits.put("apple", 10);
    fruits.put("banana", 12);
    fruits.put("pineapple", 4);

    fruits.get("pineapple");
    fruits.get("apple");
    fruits.get("banana");
    fruits.get("apple");
    fruits.put("plum", 100);   // pineapple is least recently used -> evicted

    EMB_CHECK(!fruits.get("pineapple").has_value());
    EMB_CHECK(fruits.get("plum") == 100);
    EMB_CHECK(fruits.get("apple") == 10);
    EMB_CHECK(fruits.size() == 3);

    std::printf("MRU -> LRU: ");
    fruits.for_each_mru([](const Key& k, int v) { std::printf("%s=%d ", k.text, v); });
    std::printf("\n");

    return emb::report("04_containers/_4_fixed_lru_cache");
}
