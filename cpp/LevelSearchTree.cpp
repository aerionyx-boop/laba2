#include "LevelSearchTree.hpp"

using namespace std;

void LevelSearchTree::insert(int64_t key) {
    auto link = &root;
    while (*link) {
        if (key == (*link)->key) return;
        link = key < (*link)->key ? &(*link)->left : &(*link)->right;
    }
    *link = make_unique<Node>(Node{key, nullptr, nullptr});
}

vector<int64_t> LevelSearchTree::rightView() const {
    vector<int64_t> result;
    vector<const Node*> level, next;
    if (root) level.push_back(root.get());
    while (!level.empty()) {
        result.push_back(level.back()->key);
        next.clear();
        for (const Node* node : level) {
            if (node->left) next.push_back(node->left.get());
            if (node->right) next.push_back(node->right.get());
        }
        level.swap(next);
    }
    return result;
}
