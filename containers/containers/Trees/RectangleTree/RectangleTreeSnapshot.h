#pragma once

#include <optional>
#include <vector>
#include "Rectangle.h"
#include "../../../../types.h"

/// @brief Copia del árbol que se puede recorrer sin acceder a las páginas originales.
struct RectangleTreeSnapshot {
    struct Entry {
        Rectangle bounds;
        std::optional<Ref> ref;
    };

    struct Page {
        Rectangle bounds;
        size_t depth;
        std::vector<Entry> entries;
        std::vector<size_t> children;
    };

    std::optional<size_t> root;
    std::vector<Page> pages;
};
