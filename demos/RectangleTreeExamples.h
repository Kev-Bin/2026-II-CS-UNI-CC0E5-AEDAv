#pragma once

#include "../containers/containers/Trees/RectangleTree/RectangleTree.h"

namespace rectangle_tree_examples {

struct Record {
    Rectangle bounds;
    Ref ref;
};

inline constexpr Record records[] = {
    {{0, 0, 2, 2}, 1},
    {{10, 10, 12, 12}, 2},
    {{0, 0, 2, 2}, 3},
    {{11, 11, 13, 13}, 4},
    {{1, 0, 3, 1}, 5}
};

inline constexpr Rectangle query{1, 1, 10, 10};

inline bool insert(RectangleTree& tree, const Record& record) {
    return tree.push(record.bounds, record.ref);
}

inline bool remove(RectangleTree& tree, const Record& record) {
    return tree.remove(record.bounds, record.ref);
}

} // namespace rectangle_tree_examples
