#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

template <typename Value, typename Reference>
struct BTreeSnapshot {
    using reference_type = Reference;

    struct Page {
        std::vector<std::pair<Value, Reference>> entries;
        std::vector<std::size_t> children;
        std::optional<std::size_t> nextLeaf;
    };

    std::size_t order;
    std::optional<std::size_t> root;
    std::vector<Page> pages;
};
