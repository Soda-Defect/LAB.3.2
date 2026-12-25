#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <algorithm>
#include <limits>
#include <utility>
#include "common/Exceptions.h"
#include "smart_pointer/UnqPtr.h"
#include "common/KeyLess.h"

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
    int countNodes = 0;
    KeyLess<K> less_;

    static int BalanceFactor(const Node &node) {
        int left = node.left ? node.left->height : 0;
        int right = node.right ? node.right->height : 0;

        return left - right;
    }

    static void UpdateHeight(Node &node) {
        int left = node.left ? node.left->height : 0;
        int right = node.right ? node.right->height : 0;

        node.height = 1 + std::max(left, right);
    }

    static UnqPtr<Node> RotateLeft(UnqPtr<Node> node) {
        auto top = std::move(node->right);
        node->right = std::move(top->left);
        UpdateHeight(*node);
        top->left = std::move(node);
        UpdateHeight(*top);

        return top;
    }

    static UnqPtr<Node> RotateRight(UnqPtr<Node> node) {
        auto top = std::move(node->left);
        node->left = std::move(top->right);
        UpdateHeight(*node);
        top->right = std::move(node);
        UpdateHeight(*top);
        
        return top;
    }

    static UnqPtr<Node> Rebalance(UnqPtr<Node> node) {
        if(!node)
            return {};
        UpdateHeight(*node);
        const int balance = BalanceFactor(*node);
        if (balance > 1) {
            if (BalanceFactor(*node->left) < 0)
                node->left = RotateLeft(std::move(node->left));
            return RotateRight(std::move(node));
        } else if (balance < -1) {
            if (BalanceFactor(*node->right) > 0)
                node->right = RotateRight(std::move(node->right));
            return RotateLeft(std::move(node));
        }
        return node;
    }

    static std::pair<UnqPtr<Node>, UnqPtr<Node>> DetachMinimum(UnqPtr<Node> node) {
        if (!node->left) {
            auto rest = std::move(node->right);
            return {std::move(node), std::move(rest)};
        }
        auto [minimum, rest] = DetachMinimum(std::move(node->left));
        node->left = std::move(rest);
        return {std::move(minimum), Rebalance(std::move(node))};
    }

    static UnqPtr<Node> EraseRoot(UnqPtr<Node> node) {
        if (!node->left)
            return std::move(node->right);
        if (!node->right)
            return std::move(node->left);
        auto [minimum, rest] = DetachMinimum(std::move(node->right));
        minimum->left = std::move(node->left);
        minimum->right = std::move(rest);
        return Rebalance(std::move(minimum));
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

    void Insert(Node &node, const K &key, const V &value) {
        if (less_(key, node.key))
            if (node.left) {
                Insert(*node.left, key, value);
                node.left = Rebalance(std::move(node.left));
            } else {
                node.left = make_unq<Node>(key, value);
            }
        else if (less_(node.key, key))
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
    AvlTree(const AvlTree &other) : root_(Clone(other.Root())), countNodes(other.countNodes) {}
    AvlTree(AvlTree &&other) noexcept
        : root_(std::move(other.root_)), countNodes(std::exchange(other.countNodes, 0)) {}

    AvlTree &operator=(AvlTree other) noexcept {
        root_.Swap(other.root_);
        std::swap(countNodes, other.countNodes);
        return *this;
    }

    const Node *Root() const noexcept { return root_.Get(); }
    int Count() const noexcept { return countNodes; }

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
        if (countNodes == std::numeric_limits<int>::max())
            throw SizeException("Слишком много узлов дерева");
        if (root_) {
            Insert(*root_, key, value);
            root_ = Rebalance(std::move(root_));
        } else {
            root_ = make_unq<Node>(key, value);
        }
        ++countNodes;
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
        --countNodes;
        return true;
    }
};

#endif
