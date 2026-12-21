#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <limits>
#include <utility>
#include "common/Exceptions.h"
#include "domain/DomainTypes.h"
#include "smart_pointer/UnqPtr.h"
#include "AvlTreeAlgorithms.h"

template<class K, class V>
class AvlTree {
public:
    struct Node {
        K key;
        V value;
        UnqPtr<Node> left, right;
        int height = 1;

        Node(const K &key, const V &value) : key(key), value(value) {}
    };

private:
    UnqPtr<Node> root_;
    int count_ = 0;
    ValueLess<K> less_;

    void Insert(Node &node, const K &key, const V &value) {
        if (less_(key, node.key))
            if (node.left) {
                Insert(*node.left, key, value);
                node.left = Rebalance(std::move(node.left));
            } else {
                node.left = make_unq<Node>(key, value);
            }
        else if (less_(key, node.key))
            if (node.right) {
                Insert(*node.right, key, value);
                node.right = Rebalance(std::move(node.right));
            } else {
                node.right = make_unq<Node>(key, value);
            }
        else{
            throw OperationException("Ключ уже существует");
        }
    }

    bool RemoveNode(Node& node, const K& key) {
        bool left = less_(key, node.key);
        if (left ? !node.left : !node.right)
            return false;
        Node& child = left ? *node.left : *node.right;
        bool found = !less_(key, child.key) && !less_(child.key, key);
        if (!found && !RemoveNode(child, key))
            return false;
        if (left) {
            node.left = found ? EraseRoot(std::move(node.left)) : Rebalance(std::move(node.left));
        } else {
            node.right = found ? EraseRoot(std::move(node.right)) : Rebalance(std::move(node.right));
        }
        return true;
    }

public:
    AvlTree() = default;
    AvlTree(const AvlTree &other) : root_(Clone(other.Root())), count_(other.count_) {}
    AvlTree(AvlTree &&other) noexcept
        : root_(std::move(other.root_)), count_(std::exchange(other.count_, 0)) {}

    AvlTree &operator=(AvlTree other) noexcept {
        root_.Swap(other.root_);
        std::swap(count_, other.count_);
        return *this;
    }

    const Node *Root() const noexcept { return root_.Get(); }
    int Count() const noexcept { return count_; }

    const Node *FindNode(const K &key) const {
        auto *node = Root();
        while (node) {
            if (less_(key, node->key))
                node = node->left.Get();
            else if (less_(node->key, key))
                node = node->right.Get();
            else
                return node;
        }
        return nullptr;
    }

    void Add(const K &key, const V &value) {
        if (count_ == std::numeric_limits<int>::max())
            throw SizeException("Слишком много узлов дерева");
        if (root_) {
            Insert(*root_, key, value);
            root_ = Rebalance(std::move(root_));
        } else {
            root_ = make_unq<Node>(key, value);
        }
        ++count_;
    }

    bool Remove(const K &key) {
        if (!root_)
            return false;
        if (!less_(key, root_->key) && !less_(root_->key, key)) {
            root_ = EraseRoot(std::move(root_));
        } else {
            if (!RemoveNode(*root_, key))
                return false;
            root_ = Rebalance(std::move(root_));
        }
        --count_;
        return true;
    }
};

#endif
