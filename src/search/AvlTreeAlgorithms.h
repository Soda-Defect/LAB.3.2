#ifndef AVL_TREE_ALGORITHMS_H
#define AVL_TREE_ALGORITHMS_H

#include <algorithm>
#include <utility>
#include "common/Exceptions.h"
#include "domain/DomainTypes.h"
#include "smart_pointer/UnqPtr.h"

template<class Node>
int BalanceFactor(const Node &node) {
    int left = node.left ? node.left->height : 0;
    int right = node.right ? node.right->height : 0;

    return left - right;
}

template<class Node>
void UpdateHeight(Node &node) {
    int left = node.left ? node.left->height : 0;
    int right = node.right ? node.right->height : 0;

    node.height = 1 + std::max(left, right);
}

template<class Node>
UnqPtr<Node> RotateLeft(UnqPtr<Node> node) {
    auto top = std::move(node->right);
    node->right = std::move(top->left);
    UpdateHeight(*node);
    top->left = std::move(node);
    UpdateHeight(*top);

    return top;
}

template<class Node>
UnqPtr<Node> RotateRight(UnqPtr<Node> node) {
    auto top = std::move(node->left);
    node->left = std::move(top->right);
    UpdateHeight(*node);
    top->right = std::move(node);
    UpdateHeight(*top);
    
    return top;
}

template<class Node>
UnqPtr<Node> Rebalance(UnqPtr<Node> node) {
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

template<class Node>
std::pair<UnqPtr<Node>, UnqPtr<Node>> DetachMinimum(UnqPtr<Node> node) {
    if (!node->left) {
        auto rest = std::move(node->right);
        return {std::move(node), std::move(rest)};
    }
    auto [minimum, rest] = DetachMinimum(std::move(node->left));
    node->left = std::move(rest);
    return {std::move(minimum), Rebalance(std::move(node))};
}

template<class Node>
UnqPtr<Node> EraseRoot(UnqPtr<Node> node) {
    if (!node->left)
        return std::move(node->right);
    if (!node->right)
        return std::move(node->left);
    auto [minimum, rest] = DetachMinimum(std::move(node->right));
    minimum->left = std::move(node->left);
    minimum->right = std::move(rest);
    return Rebalance(std::move(minimum));
}

template<class Node>
UnqPtr<Node> Clone(const Node *node) {
    if (!node)
        return {};
    auto copy = make_unq<Node>(node->key, node->value);
    copy->left = Clone(node->left.Get());
    copy->right = Clone(node->right.Get());
    copy->height = node->height;
    return copy;
}

#endif