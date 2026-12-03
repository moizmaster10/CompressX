#pragma once

// Complexity:
// - tree_size / tree_height / destroy_tree / traversals: O(n) time, O(h) stack space
// - is_leaf: O(1)

#include <algorithm>
#include <cstddef>
#include <utility>

namespace compressx::dsa {

template <typename T>
struct BinaryTreeNode {
    T value;
    BinaryTreeNode* left = nullptr;
    BinaryTreeNode* right = nullptr;

    template <typename U>
    explicit BinaryTreeNode(U&& v, BinaryTreeNode* l = nullptr, BinaryTreeNode* r = nullptr)
        : value(std::forward<U>(v)), left(l), right(r) {}

    bool is_leaf() const noexcept { return left == nullptr && right == nullptr; }
};

template <typename T>
void destroy_tree(BinaryTreeNode<T>* root) noexcept {
    if (!root) return;
    destroy_tree(root->left);
    destroy_tree(root->right);
    delete root;
}

template <typename T>
std::size_t tree_size(const BinaryTreeNode<T>* root) noexcept {
    if (!root) return 0;
    return 1 + tree_size(root->left) + tree_size(root->right);
}

template <typename T>
std::size_t tree_height(const BinaryTreeNode<T>* root) noexcept {
    if (!root) return 0;
    return 1 + std::max(tree_height(root->left), tree_height(root->right));
}

template <typename T, typename Fn>
void preorder(const BinaryTreeNode<T>* root, Fn&& fn) {
    if (!root) return;
    fn(root->value);
    preorder(root->left, fn);
    preorder(root->right, fn);
}

template <typename T, typename Fn>
void inorder(const BinaryTreeNode<T>* root, Fn&& fn) {
    if (!root) return;
    inorder(root->left, fn);
    fn(root->value);
    inorder(root->right, fn);
}

template <typename T, typename Fn>
void postorder(const BinaryTreeNode<T>* root, Fn&& fn) {
    if (!root) return;
    postorder(root->left, fn);
    postorder(root->right, fn);
    fn(root->value);
}

} // namespace compressx::dsa
