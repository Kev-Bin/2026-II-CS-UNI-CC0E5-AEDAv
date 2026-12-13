/** @file TreeLayout.h
 * @brief Cálculo de posiciones de páginas para las vistas de árboles.
 */
#pragma once

#include <algorithm>
#include <vector>
#include "../types.h"

/// @brief Centro y dimensiones horizontales de una página y su subárbol.
struct TreePagePosition {
    SceneUnit x = 0; ///< Coordenada horizontal del centro de la página.
    SceneUnit y = 0; ///< Coordenada vertical del centro de la página.
    SceneUnit width = 0; ///< Ancho de la página.
    SceneUnit subtreeWidth = 0; ///< Ancho reservado para la página y sus descendientes.
};

inline constexpr SceneUnit treeCellWidth = 1.5; ///< Ancho de una celda en unidades de la escena.
inline constexpr SceneUnit treePageHeight = 0.85; ///< Altura de una página en unidades de la escena.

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
    constexpr SceneUnit gap = 0.6;
    constexpr SceneUnit levelHeight = 2.0;
    std::vector<TreePagePosition> positions(tree.pages.size());
    if (!tree.root)
        return positions;

    auto measure = [&](auto& self, PageIndex index) -> SceneUnit {
        auto& position = positions[index];
        const auto& page = tree.pages[index];
        position.width = treeCellWidth * std::max(EntryCount{1}, page.entries.size());
        SceneUnit childrenWidth = 0;
        for (const auto child : page.children)
            childrenWidth += self(self, child) + gap;
        if (!page.children.empty())
            childrenWidth -= gap;
        position.subtreeWidth = std::max(position.width, childrenWidth);
        return position.subtreeWidth;
    };
    measure(measure, *tree.root);

    auto place = [&](auto& self, PageIndex index, SceneUnit left, SceneUnit y) -> void {
        auto& position = positions[index];
        position.x = left + position.subtreeWidth / 2;
        position.y = y;
        const auto& children = tree.pages[index].children;
        if (children.empty())
            return;
        SceneUnit childrenWidth = gap * (children.size() - 1);
        for (const auto child : children)
            childrenWidth += positions[child].subtreeWidth;
        SceneUnit childLeft = position.x - childrenWidth / 2;
        for (const auto child : children) {
            self(self, child, childLeft, y - levelHeight);
            childLeft += positions[child].subtreeWidth + gap;
        }
    };
    place(place, *tree.root, -positions[*tree.root].subtreeWidth / 2, 0);
    return positions;
}
