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
}
}
