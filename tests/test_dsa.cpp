#include <gtest/gtest.h>

#include <numeric>
#include <string>
#include <thread>
#include <vector>

#include "dsa/hash_table.hpp"
#include "dsa/linked_list.hpp"
#include "dsa/min_heap.hpp"
#include "dsa/queue.hpp"
#include "dsa/stack.hpp"
#include "dsa/tree.hpp"

using namespace compressx::dsa;

TEST(MinHeapTest, PushPopOrderAndExceptions) {
    MinHeap<int> heap;
    EXPECT_TRUE(heap.empty());
    EXPECT_THROW(heap.top(), std::out_of_range);
    EXPECT_THROW(heap.pop(), std::out_of_range);

    for (int v : {5, 1, 9, 3, 7, 2, 8}) {
        heap.push(v);
    }
    EXPECT_EQ(heap.size(), 7u);

    std::vector<int> out;
    while (!heap.empty()) {
        out.push_back(heap.extract_min());
    }
    EXPECT_EQ(out, (std::vector<int>{1, 2, 3, 5, 7, 8, 9}));
}

TEST(LinkedListTest, PushPopEraseAndMove) {
    LinkedList<int> list;
    auto* n1 = list.push_back(10);
    auto* n2 = list.push_back(20);
    auto* n0 = list.push_front(5);
    EXPECT_EQ(list.size(), 3u);
    EXPECT_EQ(list.front(), 5);
    EXPECT_EQ(list.back(), 20);

    list.erase(n1);
    EXPECT_EQ(list.size(), 2u);
    EXPECT_EQ(n0->next, n2);
    EXPECT_EQ(n2->prev, n0);

    LinkedList<int> moved(std::move(list));
    EXPECT_TRUE(list.empty());
    EXPECT_EQ(moved.size(), 2u);

    moved.pop_front();
    moved.pop_back();
    EXPECT_TRUE(moved.empty());
}

TEST(StackTest, LifoBehavior) {
    Stack<std::string> st;
    EXPECT_TRUE(st.empty());
    EXPECT_THROW(st.pop(), std::out_of_range);

    st.push("a");
    st.push("b");
    st.push("c");
    EXPECT_EQ(st.top(), "c");
    st.pop();
    EXPECT_EQ(st.top(), "b");
    st.clear();
    EXPECT_TRUE(st.empty());
}

TEST(QueueTest, FifoAndGrowth) {
    Queue<int> q;
    for (int i = 0; i < 25; ++i) {
        q.push(i);
        if (i % 3 == 0 && !q.empty()) {
            q.pop();
        }
    }
    int prev = -1;
    while (!q.empty()) {
        EXPECT_GT(q.front(), prev);
        prev = q.front();
        q.pop();
    }
    EXPECT_THROW(q.front(), std::out_of_range);
}

TEST(BoundedQueueTest, MultiThreadedProducerConsumer) {
    BoundedQueue<int> bq(4);
    constexpr int kCount = 200;
    std::vector<int> consumed;

    std::thread producer([&] {
        for (int i = 1; i <= kCount; ++i) {
            EXPECT_TRUE(bq.push(i));
        }
        bq.close();
    });

    std::thread consumer([&] {
        int val = 0;
        while (bq.pop(val)) {
            consumed.push_back(val);
        }
    });

    producer.join();
    consumer.join();

    ASSERT_EQ(consumed.size(), static_cast<std::size_t>(kCount));
    for (int i = 0; i < kCount; ++i) {
        EXPECT_EQ(consumed[i], i + 1);
    }
}

TEST(HashTableTest, InsertFindEraseRehash) {
    HashTable<int, int> ht(4);
    for (int i = 0; i < 100; ++i) {
        EXPECT_TRUE(ht.insert(i, i * 10));
    }
    EXPECT_EQ(ht.size(), 100u);
    EXPECT_FALSE(ht.insert(42, 999));
    ASSERT_NE(ht.find(42), nullptr);
    EXPECT_EQ(*ht.find(42), 999);

    for (int i = 0; i < 50; ++i) {
        EXPECT_TRUE(ht.erase(i));
    }
    EXPECT_EQ(ht.size(), 50u);
    EXPECT_FALSE(ht.contains(10));
    EXPECT_TRUE(ht.contains(75));

    ht[10] = 123;
    EXPECT_EQ(ht[10], 123);
}

TEST(TreeTest, SizeHeightAndTraversals) {
    auto* left = new BinaryTreeNode<int>(2, new BinaryTreeNode<int>(1), new BinaryTreeNode<int>(3));
    auto* right = new BinaryTreeNode<int>(6);
    auto* root = new BinaryTreeNode<int>(4, left, right);

    EXPECT_EQ(tree_size(root), 5u);
    EXPECT_EQ(tree_height(root), 3u);
    EXPECT_FALSE(root->is_leaf());
    EXPECT_TRUE(right->is_leaf());

    std::vector<int> in;
    inorder(root, [&](int v) { in.push_back(v); });
    EXPECT_EQ(in, (std::vector<int>{1, 2, 3, 4, 6}));

    destroy_tree(root);
}
