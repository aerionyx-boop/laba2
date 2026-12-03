#ifndef LEVELSEARCHTREE_HPP
#define LEVELSEARCHTREE_HPP

#include <cstdint>
#include <memory>
#include <vector>

class LevelSearchTree {
    struct Node {
        int64_t key;
        std::unique_ptr<Node> left, right;
    };
    std::unique_ptr<Node> root;

public:
    void insert(int64_t key);
    std::vector<int64_t> rightView() const;
};

#endif
