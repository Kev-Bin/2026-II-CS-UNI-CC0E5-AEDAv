/** @file RectangleTreeSnapshot.h
 * @brief Copia de las páginas, envolventes y registros de un R-tree.
 */
#pragma once

#include <optional>
#include <vector>
#include "Rectangle.h"
#include "../../../../types.h"

/**
 * @brief Copia independiente de las páginas del árbol.
 * @see RectangleTree::snapshot
 */
struct RectangleTreeSnapshot {
    /// @brief Registro de hoja o envolvente de una rama.
    struct Entry {
        Rectangle bounds; ///< Rectángulo del registro o envolvente del hijo.
        std::optional<Ref> ref; ///< Referencia en las hojas. Sin valor en las ramas.
    };

    /// @brief Página con sus envolventes y enlaces por índice.
    struct Page {
        Rectangle bounds; ///< Envolvente mínima de todas las entradas.
        Depth depth; ///< Distancia desde la raíz en número de enlaces.
        std::vector<Entry> entries; ///< Entradas en el orden de la página original.
        std::vector<PageIndex> children; ///< Índices de hijos en el orden de @c entries. Vacío en hojas.
    };

    std::optional<PageIndex> root; ///< Índice de la raíz. Sin valor si el árbol está vacío.
    std::vector<Page> pages; ///< Páginas copiadas en preorden.
};
