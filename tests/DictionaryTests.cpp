#include <algorithm>
#include <cstdlib>
#include "TestSupport.h"
#include "search/Dictionary.h"

namespace CatalogTests {
namespace {
TEST(DictionaryTests, FindsValuesByKey) {
    RecordProperty("description", "Словарь — вставка и поиск по ключу");
    TreeDictionary<int, int> storage;
    IDictionary<int, int> &dictionary = storage;
    EXPECT_FALSE(dictionary.ContainsKey(2)) << "Пустой словарь";
    dictionary.Add(2, 20);
    dictionary.Add(1, 30);
    dictionary.Add(3, 10);
    EXPECT_EQ(dictionary.GetCount(), 3);
    EXPECT_TRUE(dictionary.ContainsKey(1));
    EXPECT_EQ(dictionary.Get(1), 30);
    EXPECT_EQ(dictionary.Get(2), 20);
    EXPECT_EQ(dictionary.Get(3), 10);
}

TEST(DictionaryTests, RejectsDuplicateKeyAndAcceptsEqualValues) {
    RecordProperty("description", "Словарь — уникальность ключей и равные значения");
    TreeDictionary<int, int> dictionary;
    dictionary.Add(2, 20);
    dictionary.Add(1, 20);
    EXPECT_THROW(dictionary.Add(2, 99), OperationException);
    EXPECT_EQ(dictionary.GetCount(), 2);
    EXPECT_EQ(dictionary.Get(1), 20);
    EXPECT_EQ(dictionary.Get(2), 20);
}

TEST(DictionaryTests, RemovesRootAndPreservesPairs) {
    RecordProperty("description", "Словарь — удаление корня и сохранность оставшихся пар");
    TreeDictionary<int, int> storage;
    IDictionary<int, int> &dictionary = storage;
    dictionary.Add(2, 20);
    dictionary.Add(1, 10);
    dictionary.Add(3, 30);
    dictionary.Remove(2);
    EXPECT_EQ(dictionary.GetCount(), 2);
    EXPECT_FALSE(dictionary.ContainsKey(2));
    EXPECT_EQ(dictionary.Get(1), 10);
    EXPECT_EQ(dictionary.Get(3), 30);
    EXPECT_THROW(dictionary.Get(2), PathException);
    EXPECT_THROW(dictionary.Remove(2), PathException);
}

int checkAvlHeight(const AvlTree<int, int>::Node *node, int low, int high) {
    if (!node)
        return 0;
    EXPECT_LT(low, node->key);
    EXPECT_LT(node->key, high);
    EXPECT_EQ(node->value, node->key * 10);
    const int leftHeight = checkAvlHeight(node->left.Get(), low, node->key);
    const int rightHeight = checkAvlHeight(node->right.Get(), node->key, high);
    EXPECT_LE(std::abs(leftHeight - rightHeight), 1) << "Ключ " << node->key;
    const int height = 1 + std::max(leftHeight, rightHeight);
    EXPECT_EQ(node->height, height) << "Ключ " << node->key;
    return height;
}

TEST(AvlTreeTests, BalancesAllInsertionCases) {
    RecordProperty("description", "AVL-дерево — четыре случая балансировки при вставке");
    const int orders[][3] = {{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}};
    for (const auto &order : orders) {
        AvlTree<int, int> tree;
        for (const int key : order)
            tree.Add(key, key * 10);
        ASSERT_NE(tree.Root(), nullptr);
        EXPECT_EQ(tree.Root()->key, 2);
        EXPECT_EQ(checkAvlHeight(tree.Root(), 0, 4), 2);
    }
}

TEST(AvlTreeTests, StaysBalancedAfterRemovingRoots) {
    RecordProperty("description", "AVL-дерево — баланс после последовательных удалений корня");
    AvlTree<int, int> tree;
    const int size = 127;
    for (int key = 1; key <= size; ++key)
        tree.Add(key, key * 10);
    EXPECT_EQ(checkAvlHeight(tree.Root(), 0, size + 1), 7);

    for (int remaining = size - 1; remaining >= 0; --remaining) {
        ASSERT_NE(tree.Root(), nullptr);
        const int key = tree.Root()->key;
        ASSERT_TRUE(tree.Remove(key));
        EXPECT_EQ(tree.FindNode(key), nullptr);
        EXPECT_EQ(tree.Count(), remaining);
        checkAvlHeight(tree.Root(), 0, size + 1);
    }
    EXPECT_EQ(tree.Root(), nullptr);
}
}
}
