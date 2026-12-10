#pragma once

#include <string>

namespace campus::dsa {

/**
 * @brief Snapshot of a tree node exported for live graphical rendering.
 */
struct TreeNodeVisual {
    std::string key;
    std::string label;
    std::string parentKey;
    bool isLeftChild = false;
    int depth = 0;
    int height = 1;
    int balanceFactor = 0;
    int inorderIndex = 0; // Horizontal layout slot determined by inorder traversal
};

} // namespace campus::dsa
