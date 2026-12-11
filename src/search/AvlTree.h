#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <limits>
#include <utility>
#include "common/Exceptions.h"
#include "domain/DomainTypes.h"
#include "smart_pointer/UnqPtr.h"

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

    static int Height(const UnqPtr<Node> &node) noexcept {
        return node ? node->height : 0;
    }

    static int BalanceFactor(const Node &node) noexcept {
        return Height(node.left) - Height(node.right);
    }

    static void UpdateHeight(Node &node) noexcept {
        node.height = 1 + std::max(Height(node.left), Height(node.right));
    }

    static void RotateLeft(UnqPtr<Node> &node) noexcept {
        auto top = std::move(node->right);
        node->right = std::move(top->left);
        UpdateHeight(*node);
        top->left = std::move(node);
        UpdateHeight(*top);
        node = std::move(top);
    }

    static void RotateRight(UnqPtr<Node> &node) noexcept {
        auto top = std::move(node->left);
        node->left = std::move(top->right);
        UpdateHeight(*node);
        top->right = std::move(node);
        UpdateHeight(*top);
        node = std::move(top);
    }

    static void Rebalance(UnqPtr<Node> &node) noexcept {
        UpdateHeight(*node);
        const int balance = BalanceFactor(*node);
        if (balance > 1) {
            if (BalanceFactor(*node->left) < 0)
                RotateLeft(node->left);
            RotateRight(node);
        } else if (balance < -1) {
            if (BalanceFactor(*node->right) > 0)
                RotateRight(node->right);
            RotateLeft(node);
        }
    }

    void Insert(UnqPtr<Node> &node, const K &key, const V &value) {
        if (!node) {
            node = make_unq<Node>(key, value);
            return;
        }
        if (less_(key, node->key))
            Insert(node->left, key, value);
        else if (less_(node->key, key))
            Insert(node->right, key, value);
        else
            throw OperationException("Ключ уже существует");
        Rebalance(node);
    }

    static UnqPtr<Node> DetachMinimum(UnqPtr<Node> &node) noexcept {
        if (!node->left) {
            auto minimum = std::move(node);
            node = std::move(minimum->right);
            return minimum;
        }
        auto minimum = DetachMinimum(node->left);
        Rebalance(node);
        return minimum;
    }

    bool RemoveNode(UnqPtr<Node> &node, const K &key) {
        if (!node)
            return false;
        if (less_(key, node->key)) {
            if (!RemoveNode(node->left, key))
                return false;
        } else if (less_(node->key, key)) {
            if (!RemoveNode(node->right, key))
                return false;
        } else {
            auto removed = std::move(node);
            if (!removed->left) {
                node = std::move(removed->right);
                return true;
            }
            if (!removed->right) {
                node = std::move(removed->left);
                return true;
            }
            node = DetachMinimum(removed->right);
            node->left = std::move(removed->left);
            node->right = std::move(removed->right);
        }
        Rebalance(node);
        return true;
    }

    static UnqPtr<Node> Clone(const Node *node) {
        if (!node)
            return {};
        auto copy = make_unq<Node>(node->key, node->value);
        copy->left = Clone(node->left.Get());
        copy->right = Clone(node->right.Get());
        copy->height = node->height;
        return copy;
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
        Insert(root_, key, value);
        ++count_;
    }

    bool Remove(const K &key) {
        if (!RemoveNode(root_, key))
            return false;
        --count_;
        return true;
    }
};

#endif
