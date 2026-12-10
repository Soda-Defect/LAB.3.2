#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <limits>
#include "BinaryTree/BinaryTree.h"
#include "containers/LinkedList.h"

template<class K, class V>
class IDictionary {
public:
    virtual ~IDictionary() = default;
    virtual int GetCount() const = 0;
    virtual int GetCapacity() const = 0;
    virtual bool ContainsKey(const K &key) const = 0;
    virtual const V &Get(const K &key) const = 0;
    virtual void Add(const K &key, const V &value) = 0;
    virtual void Remove(const K &key) = 0;
};

template<class K, class V>
class TreeDictionary : public IDictionary<K, V> {
    BinaryTree<K, V> tree_{true};
public:
    TreeDictionary() = default;

    explicit TreeDictionary(const DynamicArray<KeyValue<K, V>> &entries) : tree_(BinaryTree<K, V>::FromLevelOrder(entries, true)) {} 
    int GetCount() const override { return tree_.Count(); }
    int GetCapacity() const override { return std::numeric_limits<int>::max(); }
    bool ContainsKey(const K &key) const override { return tree_.Contains(key); }
    const V &Get(const K &key) const override { return tree_.Get(key); }
    void Add(const K &key, const V &value) override { tree_.Add(key, value); }
    void Remove(const K &key) override {
        if (!tree_.Remove(key))
            throw PathException("Ключ не найден");
    }
    const V *Find(const K &key) const {
        const auto *node = tree_.FindNode(key);
        return node ? &node->value : nullptr;
    }
    template<class Visitor>
    void VisitRange(const K &low, const K &high, Visitor visit) const {
        LinkedList<const Node<K, V> *> path;
        auto *node = tree_.Root();
        while (node || !path.IsEmpty()) {
            while (node) {
                if (node->key < low) {
                    node = node->right.Get();
                } else {
                    path.push_back(node);
                    node = node->left.Get();
                }
            }
            if (path.IsEmpty()) break;
            node = path.pop_back();
            if (high < node->key) break;
            visit(node->value);
            node = node->right.Get();
        }
    }
};

#endif