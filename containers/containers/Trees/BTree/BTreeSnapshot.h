/** @file BTreeSnapshot.h
 * @brief Representación por valor de las páginas de un árbol B, B+ o B*.
 */
#pragma once

#include "../../../../types.h"
#include <optional>
#include <utility>
#include <vector>

/**
 * @brief Copia de la estructura y los registros del árbol en un instante.
 *
 * Los enlaces son índices de @c pages. Cada copia tiene su propio espacio de
 * índices y puede recorrerse después de modificar o destruir el árbol original.
 *
 * @tparam Value Tipo de las claves almacenadas.
 * @tparam Reference Tipo de la referencia asociada a una clave.
 * @see BTree::snapshot
 */
template <typename Value, typename Reference>
struct BTreeSnapshot {
    using reference_type = Reference; ///< Tipo de referencia expuesto al consumidor.

    /// @brief Contenido de una página en el orden del comparador del árbol.
    struct Page {
        std::vector<std::pair<Value, Reference>> entries; ///< Claves y referencias en orden.
        std::vector<PageIndex> children; ///< Índices de los hijos en orden. Vacío en hojas.
        std::optional<PageIndex> nextLeaf; ///< Siguiente hoja enlazada, si existe (B+).
    };

    Order order; ///< Orden configurado del árbol.
    std::optional<PageIndex> root; ///< Índice de la raíz. Sin valor si el árbol está vacío.
    std::vector<Page> pages; ///< Páginas copiadas en preorden, empezando por la raíz.
};
