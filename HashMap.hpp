#pragma once

// based on
// https://github.com/MiniCodeHub/Cplusplus/blob/main/HashMap.cpp
// https://github.com/TheAlgorithms/C-Plus-Plus/tree/master/hashing
// https://github.com/koeppl/separate_chaining/tree/master
// https://habr.com/ru/articles/897924/

#include "List.hpp"

#include <boost/container_hash/hash.hpp>

// STL
#include <cmath>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <cassert>
#include <concepts>
#include <utility>
#include <functional>
#include <cstddef>
#include <iterator>
#include <type_traits>

template <typename Hash, typename Key>
concept ValidHasher = requires(Hash h, Key k)
{
    { h(k) } -> std::convertible_to<std::size_t>;
};

template <typename Equal, typename Key>
concept ValidKeyEqual = requires(Equal eq, Key k)
{
    { eq(k, k) } -> std::convertible_to<bool>;
};

template <typename K, typename V, typename Hash = boost::hash<K>, typename KeyEqual = std::equal_to<K>>
requires ValidHasher<Hash, K> && ValidKeyEqual<KeyEqual, K>
class HashMap
{
public:
    using value_type = std::pair<const K, V>;
    using BucketIter = typename List<value_type>::iterator;
    using ConstBucketIter = typename List<value_type>::const_iterator;

    template <bool Const>
    class BasicIterator
    {
        friend class HashMap;
        friend class BasicIterator<!Const>;

        using MapPtr = std::conditional_t<Const, const HashMap*, HashMap*>;
        using BIter  = std::conditional_t<Const, ConstBucketIter, BucketIter>;

        MapPtr map_ = nullptr;
        size_t bucket_idx_ = 0;
        BIter elem_it_{};

        void move_to_valid()
        {
            if (!map_)
                return;
            while (bucket_idx_ < map_->buckets_.size() && elem_it_ == map_->buckets_[bucket_idx_].end())
            {
                ++bucket_idx_;
                if (bucket_idx_ < map_->buckets_.size())
                {
                    elem_it_ = map_->buckets_[bucket_idx_].begin();
                }
            }
        }

        BasicIterator(MapPtr map, size_t idx, BIter it)
            : map_(map)
            , bucket_idx_(idx)
            , elem_it_(it)
        {
            move_to_valid();
        }

    public:
        using iterator_category = std::forward_iterator_tag;
        using iterator_concept  = std::forward_iterator_tag;
        using value_type        = std::pair<const K, V>;
        using difference_type   = std::ptrdiff_t;
        using pointer           = std::conditional_t<Const, const value_type*, value_type*>;
        using reference         = std::conditional_t<Const, const value_type&, value_type&>;

        BasicIterator() = default;

        reference operator*() const { return *elem_it_; }
        pointer operator->() const { return &(*elem_it_); }

        BasicIterator& operator++()
        {
            ++elem_it_;
            move_to_valid();
            return *this;
        }

        BasicIterator operator++(int)
        {
            BasicIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        template <bool R>
        bool operator==(const BasicIterator<R>& rhs) const
        {
            if (map_ != rhs.map_ || bucket_idx_ != rhs.bucket_idx_)
                return false;
            if (map_ && bucket_idx_ == map_->buckets_.size())
                return true;
            return elem_it_ == rhs.elem_it_;
        }

        template <bool R>
        bool operator!=(const BasicIterator<R>& rhs) const
        {
            return !(*this == rhs);
        }

        operator BasicIterator<true>() const requires (!Const)
        {
            return BasicIterator<true>{map_, bucket_idx_, elem_it_};
        }
    };

    using iterator       = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;


    HashMap()
        : buckets_(default_bucket_count)
    {}

    ~HashMap() = default;

    explicit HashMap(size_t bucket_count)
        : buckets_(bucket_count > 0 ? bucket_count : default_bucket_count)
    {}

    HashMap(HashMap&& other) noexcept
        : buckets_(std::move(other.buckets_))
        , size_(other.size_)
        , max_load_factor_(other.max_load_factor_)
        , hasher_(std::move(other.hasher_))
        , key_equal_(std::move(other.key_equal_))
    {
        other.size_ = 0;
        other.buckets_.resize(default_bucket_count);
    }

    HashMap(const HashMap&) = default;
    HashMap& operator=(const HashMap&) = default;
    HashMap& operator=(HashMap&& other) noexcept
    {
        if (this != &other)
        {
            buckets_ = std::move(other.buckets_);
            size_ = other.size_;
            max_load_factor_ = other.max_load_factor_;
            hasher_ = std::move(other.hasher_);
            key_equal_ = std::move(other.key_equal_);

            other.size_ = 0;
            other.buckets_.resize(default_bucket_count);
        }
        return *this;
    }

    iterator begin()
    {
        if (buckets_.empty())
            return end();
        return iterator(this, 0, buckets_[0].begin());
    }

    const_iterator begin() const
    {
        if (buckets_.empty())
            return end();
        return const_iterator(this, 0, buckets_[0].begin());
    }

    const_iterator cbegin() const
    {
        return begin();
    }

    iterator end()
    {
        return iterator(this, buckets_.size(), BucketIter{});
    }

    const_iterator end() const
    {
        return const_iterator(this, buckets_.size(), ConstBucketIter{});
    }

    const_iterator cend() const
    {
        return end();
    }

    size_t get_bucket_index(const K& key, size_t bucket_cnt) const
    {
        return hasher_(key) % bucket_cnt;
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    size_t size() const noexcept
    {
        return size_;
    }

    size_t bucket_count() const noexcept
    {
        return buckets_.size();
    }

    float load_factor() const noexcept
    {
        if (buckets_.empty())
            return 0.0f;
        return static_cast<float>(size_) / static_cast<float>(buckets_.size());
    }

    float max_load_factor() const noexcept
    {
        return max_load_factor_;
    }

    void max_load_factor(float max_load_factor)
    {
        assert(max_load_factor > 0 && "max_load_factor must be positive");
        max_load_factor_ = max_load_factor;
        if (load_factor() > max_load_factor_)
        {
            rehash(next_capacity(buckets_.size()));
        }
    }

    void clear() noexcept
    {
        for (auto& bucket : buckets_)
        {
            bucket.clear();
        }
        size_ = 0;
    }

    void rehash(size_t count)
    {
        const size_t new_bucket_count = std::max({count, buckets_for(size_ + 1), size_t{1}});

        if (new_bucket_count == buckets_.size() && !buckets_.empty())
            return;

        decltype(buckets_) new_buckets(new_bucket_count);
        for (auto& chain : buckets_)
        {
            for (auto& e : chain) {
                const size_t idx = get_bucket_index(e.first, new_bucket_count);
                new_buckets[idx].push_back(std::move(e));
            }
        }
        buckets_ = std::move(new_buckets);
    }

    void reserve(size_t count)
    {
        const size_t required = buckets_for(count);
        if (required > buckets_.size())
        {
            rehash(required);
        }
    }

    size_t count(const K& key) const
    {
        if (buckets_.empty())
            return 0;

        const size_t idx = get_bucket_index(key, buckets_.size());
        for (const auto& item : buckets_[idx])
        {
            if (key_equal_(item.first, key))
            {
                return 1;
            }
        }
        return 0;
    }

    void erase(const K& key)
    {
        if (buckets_.empty())
            return;

        const size_t idx = get_bucket_index(key, buckets_.size());
        auto& chain = buckets_[idx];

        for (auto it = chain.begin(); it != chain.end(); ++it)
        {
            if (key_equal_(it->first, key))
            {
                chain.erase(it);
                --size_;
                return;
            }
        }
    }

    V& at(const K& key)
    {
        auto it = find(key);
        if (it == end())
        {
            throw std::out_of_range("HashMap::at: key not found");
        }
        return it->second;
    }

    const V& at(const K& key) const
    {
        if (!buckets_.empty())
        {
            const size_t idx = get_bucket_index(key, buckets_.size());
            for (const auto& item : buckets_[idx])
            {
                if (key_equal_(item.first, key))
                {
                    return item.second;
                }
            }
        }
        throw std::out_of_range("HashMap::at: key not found");
    }

    V& operator[](const K& key)
    {
        auto it = find(key);
        if (it != end())
        {
            return it->second;
        }
        auto [inserted_it, _] = insert(key, V{});
        return inserted_it->second;
    }

    const V& operator[](const K& key) const
    {
        return at(key);
    }

    iterator find(const K& key)
    {
        if (buckets_.empty())
            return end();

        const size_t idx = get_bucket_index(key, buckets_.size());
        for (auto it = buckets_[idx].begin(); it != buckets_[idx].end(); ++it)
        {
            if (key_equal_(it->first, key))
            {
                return iterator(this, idx, it);
            }
        }
        return end();
    }

    std::pair<iterator, bool> insert(const K& key, const V& value)
    {
        auto existing = find(key);
        if (existing != end())
        {
            return {existing, false};
        }

        ensure_capacity_for_insert();

        const size_t idx = get_bucket_index(key, buckets_.size());
        buckets_[idx].push_back(value_type{key, value});
        ++size_;

        auto inserted_elem = std::prev(buckets_[idx].end());
        return {iterator(this, idx, inserted_elem), true};
    }


private:

    void ensure_capacity_for_insert()
    {
        if (buckets_.empty())
        {
            buckets_.resize(default_bucket_count);
            return;
        }

        const float next_load = static_cast<float>(size_ + 1) / static_cast<float>(buckets_.size());
        if (next_load > max_load_factor_)
        {
            rehash(next_capacity(buckets_.size()));
        }
    }

    size_t next_capacity(size_t current) const noexcept
    {
        return current + current / 2;
    }

    size_t buckets_for(size_t elements) const noexcept
    {
        const float exact = static_cast<float>(elements) / max_load_factor_;
        return static_cast<size_t>(std::ceil(exact));
    }

    std::vector<List<value_type>> buckets_;
    size_t size_ = 0;
    float max_load_factor_ = 0.66;
    Hash hasher_{};
    KeyEqual key_equal_{};

    inline static constexpr size_t default_bucket_count = 10;
};
