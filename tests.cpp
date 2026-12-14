#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "HashMap.hpp"
#include "List.hpp"

TEST(ListTest, BasicOperations) {
    List<int> numbers;
    EXPECT_TRUE(numbers.empty());

    numbers.push_back(20);
    numbers.push_front(10);
    auto middle = numbers.insert(std::next(numbers.cbegin()), 15);
    ASSERT_NE(middle, numbers.end());
    EXPECT_EQ(*middle, 15);
    EXPECT_EQ(numbers.size(), 3u);
    EXPECT_EQ(numbers.front(), 10);
    EXPECT_EQ(numbers.back(), 20);
    const auto next = std::next(middle);
    EXPECT_EQ(numbers.erase(middle), next);

    numbers.push_back(30);
    numbers.pop_front();
    numbers.pop_back();
    ASSERT_EQ(numbers.size(), 1u);
    EXPECT_EQ(numbers.front(), 20);
    numbers.clear();
    EXPECT_TRUE(numbers.empty());
}

TEST(ListTest, IteratorTraversal) {
    static_assert(std::bidirectional_iterator<List<int>::iterator>);
    static_assert(std::bidirectional_iterator<List<int>::const_iterator>);

    List<int> numbers;
    numbers.push_back(10);
    numbers.push_back(20);
    numbers.push_back(30);

    auto first = numbers.begin();
    ASSERT_NE(first, numbers.end());
    *first = 11;

    const std::vector<int> forward(numbers.cbegin(), numbers.cend());
    const std::vector<int> backward(std::make_reverse_iterator(numbers.cend()),
                                    std::make_reverse_iterator(numbers.cbegin()));
    EXPECT_EQ(forward, (std::vector<int>{11, 20, 30}));
    EXPECT_EQ(backward, (std::vector<int>{30, 20, 11}));
}

TEST(HashMapTest, BasicOperations) {
    HashMap<std::string, int> stock(10);
    EXPECT_TRUE(stock.empty());
    EXPECT_EQ(stock.bucket_count(), 10u);
    EXPECT_EQ(stock.get_bucket_index("apple", 10), boost::hash<std::string>{}("apple") % 10);
    ASSERT_TRUE(stock.insert("apple", 3).second);
    auto apple = stock.find("apple");
    ASSERT_NE(apple, stock.end());
    EXPECT_EQ(apple->second, 3);
    EXPECT_EQ(stock.count("apple"), 1u);
    EXPECT_EQ(stock["pear"], 0);
    EXPECT_EQ(stock.size(), 2u);
    EXPECT_FLOAT_EQ(stock.load_factor(), 0.2f);

    stock.max_load_factor(0.5f);
    EXPECT_FLOAT_EQ(stock.max_load_factor(), 0.5f);
    stock.reserve(8);
    EXPECT_GE(stock.bucket_count(), 16u);
    stock.rehash(20);
    EXPECT_GE(stock.bucket_count(), 20u);
    EXPECT_EQ(stock.at("apple"), 3);

    stock.erase("pear");
    EXPECT_EQ(stock.size(), 1u);
    EXPECT_EQ(stock.find("pear"), stock.end());
    stock.clear();
    EXPECT_TRUE(stock.empty());
}

TEST(HashMapTest, IteratorTraversal) {
    struct IdentityHash {
        std::size_t operator()(int key) const { return static_cast<std::size_t>(key); }
    };
    using Map = HashMap<int, int, IdentityHash>;
    static_assert(std::forward_iterator<Map::iterator>);
    static_assert(std::forward_iterator<Map::const_iterator>);

    Map entries(10);
    entries.insert(2, 20);
    entries.insert(12, 120);
    entries.insert(7, 70);
    EXPECT_EQ(entries.begin(), entries.cbegin());

    std::vector<int> keys;
    for (auto it = entries.cbegin(); it != entries.cend(); ++it)
    {
        keys.push_back(it->first);
    }
    std::sort(keys.begin(), keys.end());
    EXPECT_EQ(keys, (std::vector<int>{2, 7, 12}));
}

TEST(ListTest, EmptyAndEraseLast) {
    List<int> numbers;
    EXPECT_EQ(numbers.begin(), numbers.end());
    EXPECT_THROW((void)numbers.front(), std::out_of_range);
    EXPECT_THROW((void)numbers.back(), std::out_of_range);
    EXPECT_THROW(numbers.pop_front(), std::out_of_range);
    EXPECT_THROW(numbers.pop_back(), std::out_of_range);
    EXPECT_THROW(numbers.erase(numbers.cend()), std::out_of_range);

    numbers.push_back(10);
    EXPECT_EQ(numbers.erase(numbers.cbegin()), numbers.end());
    EXPECT_EQ(numbers.size(), 0u);
    EXPECT_EQ(numbers.begin(), numbers.end());
}

TEST(HashMapTest, EmptyAndEraseLast) {
    HashMap<int, int> entries;
    EXPECT_EQ(entries.find(1), entries.end());
    EXPECT_EQ(entries.count(1), 0u);
    EXPECT_THROW((void)entries.at(1), std::out_of_range);
    EXPECT_NO_THROW(entries.erase(1));

    ASSERT_TRUE(entries.insert(1, 10).second);
    entries.erase(1);
    EXPECT_EQ(entries.size(), 0u);
    EXPECT_EQ(entries.begin(), entries.end());
}

TEST(HashMapTest, DuplicateAndCollision) {
    struct ConstantHash {
        std::size_t operator()(int) const { return 0; }
    };
    HashMap<int, int, ConstantHash> entries;

    ASSERT_TRUE(entries.insert(6, 60).second);
    ASSERT_TRUE(entries.insert(10, 100).second);
    const auto [existing, inserted] = entries.insert(6, 99);
    EXPECT_FALSE(inserted);
    ASSERT_NE(existing, entries.end());
    EXPECT_EQ(existing->second, 60);
    EXPECT_EQ(entries.size(), 2u);

    entries.erase(6);
    EXPECT_EQ(entries.count(6), 0u);
    EXPECT_EQ(entries.at(10), 100);
}

TEST(ListTest, CopyAndMove) {
    List<int> source;
    source.push_back(10);
    source.push_back(20);
    List<int> copy(source);
    List<int> assigned;
    assigned.push_back(99);
    assigned = source;

    source.front() = 11;
    EXPECT_EQ(copy.front(), 10);
    EXPECT_EQ(assigned.front(), 10);
    EXPECT_EQ(assigned.size(), 2u);

    List<int> moved(std::move(copy));
    EXPECT_TRUE(copy.empty());
    EXPECT_EQ(moved.size(), 2u);
    EXPECT_EQ(moved.front(), 10);
    EXPECT_EQ(moved.back(), 20);

    assigned = std::move(source);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(assigned.size(), 2u);
    EXPECT_EQ(assigned.front(), 11);
    EXPECT_EQ(assigned.back(), 20);
}

TEST(HashMapTest, CopyAndMove) {
    HashMap<int, int> source;
    source.insert(6, 60);
    source.insert(10, 100);
    HashMap<int, int> copy(source);
    HashMap<int, int> assigned;
    assigned.insert(99, 99);
    assigned = source;

    source.at(6) = 61;
    EXPECT_EQ(copy.at(6), 60);
    EXPECT_EQ(assigned.at(6), 60);
    EXPECT_EQ(assigned.count(99), 0u);

    HashMap<int, int> moved(std::move(copy));
    EXPECT_TRUE(copy.empty());
    EXPECT_EQ(moved.size(), 2u);
    EXPECT_EQ(moved.at(6), 60);
    EXPECT_EQ(moved.at(10), 100);

    assigned = std::move(source);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(assigned.size(), 2u);
    EXPECT_EQ(assigned.at(6), 61);
    EXPECT_EQ(assigned.at(10), 100);
}

TEST(HashMapTest, LoadFactor) {
    HashMap<int, int> entries(4);
    EXPECT_FLOAT_EQ(entries.load_factor(), 0.0f);

    entries.insert(1, 10);
    EXPECT_FLOAT_EQ(entries.load_factor(), 0.25f);

    entries.rehash(8);
    EXPECT_FLOAT_EQ(entries.load_factor(), 0.125f);

    entries.erase(1);
    EXPECT_FLOAT_EQ(entries.load_factor(), 0.0f);
}

TEST(HashMapTest, RehashUsesCurrentSize) {
    HashMap<int, int> entries(8);
    entries.max_load_factor(0.25f);
    ASSERT_TRUE(entries.insert(1, 10).second);

    entries.rehash(1);
    ASSERT_EQ(entries.bucket_count(), 4u);
    EXPECT_EQ(entries.at(1), 10);

    ASSERT_TRUE(entries.insert(5, 50).second);
    EXPECT_LE(entries.load_factor(), entries.max_load_factor());
    EXPECT_EQ(entries.at(1), 10);
    EXPECT_EQ(entries.at(5), 50);
}

TEST(HashMapTest, AutomaticRehashPreservesEntries) {
    HashMap<int, int> entries(4);
    entries.max_load_factor(0.5f);
    entries.insert(6, 60);
    entries.insert(10, 100);
    ASSERT_EQ(entries.bucket_count(), 4u);

    ASSERT_TRUE(entries.insert(14, 140).second);
    EXPECT_GT(entries.bucket_count(), 4u);
    EXPECT_LE(entries.load_factor(), entries.max_load_factor());
    EXPECT_EQ(entries.size(), 3u);
    EXPECT_EQ(entries.at(6), 60);
    EXPECT_EQ(entries.at(10), 100);
    EXPECT_EQ(entries.at(14), 140);
}
