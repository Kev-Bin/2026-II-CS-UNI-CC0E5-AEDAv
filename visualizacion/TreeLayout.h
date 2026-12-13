/** @file TreeLayout.h
 * @brief Cálculo de posiciones de páginas para las vistas de árboles.
 */
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

/// @brief Centro y dimensiones horizontales de una página y su subárbol.
struct TreePagePosition {
    double x = 0; ///< Coordenada horizontal del centro de la página.
    double y = 0; ///< Coordenada vertical del centro de la página.
    double width = 0; ///< Ancho de la página.
    double subtreeWidth = 0; ///< Ancho reservado para la página y sus descendientes.
};

inline constexpr double treeCellWidth = 1.5; ///< Ancho de una celda en unidades de la escena.
inline constexpr double treePageHeight = 0.85; ///< Altura de una página en unidades de la escena.

/**
 * @brief Distribuye las páginas por niveles con la raíz centrada en el origen.
 *
 * Primero estima el ancho de cada subárbol y luego sitúa las páginas reservando
 * ese espacio para sus descendientes.
 *
 * @tparam Snapshot Copia de un árbol con raíz opcional, entradas e índices de hijo.
 * @param tree Copia que se quiere distribuir.
 * @return Posiciones indexadas en el mismo orden que @c tree.pages.
 * @complexity O(p), con p páginas.
 */
template <typename Snapshot>
std::vector<TreePagePosition> layoutTree(const Snapshot& tree) {
    constexpr double gap = 0.6;
    constexpr double levelHeight = 2.0;
    std::vector<TreePagePosition> positions(tree.pages.size());
    if (!tree.root)
        return positions;

    auto measure = [&](auto& self, std::size_t index) -> double {
        auto& position = positions[index];
        const auto& page = tree.pages[index];
        position.width = treeCellWidth * std::max(std::size_t{1}, page.entries.size());
        double childrenWidth = 0;
        for (const auto child : page.children)
            childrenWidth += self(self, child) + gap;
        if (!page.children.empty())
            childrenWidth -= gap;
        position.subtreeWidth = std::max(position.width, childrenWidth);
        return position.subtreeWidth;
    };
    measure(measure, *tree.root);

    auto place = [&](auto& self, std::size_t index, double left, double y) -> void {
        auto& position = positions[index];
        position.x = left + position.subtreeWidth / 2;
        position.y = y;
        const auto& children = tree.pages[index].children;
        if (children.empty())
            return;
        double childrenWidth = gap * (children.size() - 1);
        for (const auto child : children)
            childrenWidth += positions[child].subtreeWidth;
        double childLeft = position.x - childrenWidth / 2;
        for (const auto child : children) {
            self(self, child, childLeft, y - levelHeight);
            childLeft += positions[child].subtreeWidth + gap;
        }
    };
    place(place, *tree.root, -positions[*tree.root].subtreeWidth / 2, 0);
    return positions;
}
