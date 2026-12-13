#pragma once

#include <vector>
#include "BTreeSnapshot.h"

enum class BTreeRebalance {
    createRoot, split, borrow, merge, redistribute, growRoot, shrinkRoot, emptyRoot
};

template <typename Value, typename Reference>
struct BTreeRebalanceTrace {
    struct Frame {
        BTreeRebalance event;
        bool before;
        std::size_t from;
        std::size_t to;
        BTreeSnapshot<Value, Reference> snapshot;
        std::vector<std::size_t> affected;
    };

    std::vector<Frame> frames;
    bool complete = true;
};
