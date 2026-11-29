// mystl/hash_table.hpp -- 散列表（链地址法 + 装载因子触发再散列）
#pragma once
#include <cstddef>
#include <functional>
#include <utility>

#include "vector.hpp"

namespace mystl {

template <class Key, class Value, class Hash = std::hash<Key>,
          class KeyEqual = std::equal_to<Key>>
class hash_table {
public:
    using value_type = std::pair<Key, Value>;

    explicit hash_table(std::size_t bucket_count = 8) {
        m_bucket_count = bucket_count < 4 ? 4 : bucket_count;
        m_buckets.resize(m_bucket_count);
    }

    std::size_t size() const noexcept { return m_size; }
    bool empty() const noexcept { return m_size == 0; }
    std::size_t bucket_count() const noexcept { return m_bucket_count; }
    double load_factor() const noexcept {
        return m_bucket_count ? static_cast<double>(m_size) / static_cast<double>(m_bucket_count)
                              : 0.0;
    }

    void clear() {
        for (auto& b : m_buckets) b.clear();
        m_size = 0;
    }

    // 已存在则覆盖旧值
    void insert(const Key& key, const Value& value) {
        std::size_t idx = bucket_of(key);
        auto& bucket = m_buckets[idx];
        for (auto& kv : bucket) {
            if (m_eq(kv.first, key)) {
                kv.second = value;
                return;
            }
        }
        bucket.push_back(value_type(key, value));
        ++m_size;
        if (load_factor() > 1.0) rehash(m_bucket_count * 2);
    }

    bool contains(const Key& key) const { return find_ptr(key) != nullptr; }

    Value* find(const Key& key) { return find_ptr(key); }
    const Value* find(const Key& key) const { return find_ptr(key); }

    bool erase(const Key& key) {
        std::size_t idx = bucket_of(key);
        auto& bucket = m_buckets[idx];
        for (std::size_t i = 0; i < bucket.size(); ++i) {
            if (m_eq(bucket[i].first, key)) {
                bucket.erase(i);
                --m_size;
                return true;
            }
        }
        return false;
    }

    // 统计全部关键字，供自检比较
    template <class Fn>
    void for_each(Fn fn) const {
        for (const auto& b : m_buckets)
            for (const auto& kv : b) fn(kv.first, kv.second);
    }

    std::size_t max_bucket_length() const {
        std::size_t m = 0;
        for (const auto& b : m_buckets)
            if (b.size() > m) m = b.size();
        return m;
    }

private:
    std::size_t bucket_of(const Key& key) const { return m_hash(key) % m_bucket_count; }

    Value* find_ptr(const Key& key) const {
        std::size_t idx = bucket_of(key);
        for (const auto& kv : m_buckets[idx]) {
            if (m_eq(kv.first, key)) return const_cast<Value*>(&kv.second);
        }
        return nullptr;
    }

    void rehash(std::size_t new_count) {
        mystl::vector<mystl::vector<value_type>> fresh;
        fresh.resize(new_count);
        for (const auto& b : m_buckets) {
            for (const auto& kv : b) {
                std::size_t idx = m_hash(kv.first) % new_count;
                fresh[idx].push_back(kv);
            }
        }
        m_buckets = std::move(fresh);
        m_bucket_count = new_count;
    }

    mystl::vector<mystl::vector<value_type>> m_buckets;
    std::size_t m_bucket_count = 0;
    std::size_t m_size = 0;
    Hash m_hash{};
    KeyEqual m_eq{};
};

}  // namespace mystl
