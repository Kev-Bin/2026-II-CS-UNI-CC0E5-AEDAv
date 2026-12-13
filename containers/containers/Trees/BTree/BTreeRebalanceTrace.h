/** @file BTreeRebalanceTrace.h
 * @brief Eventos y estados intermedios de una modificación trazada de un árbol B.
 */
#pragma once

#include <vector>
#include "BTreeSnapshot.h"

/// @brief Cambio estructural registrado durante una inserción o un borrado.
enum class BTreeRebalance {
    createRoot,   ///< Crea la primera raíz al insertar en un árbol vacío.
    split,        ///< Divide una página o amplía un grupo de hermanos.
    borrow,       ///< Presta una clave desde un hermano en el árbol B.
    merge,        ///< Fusiona páginas y reduce el número de hermanos.
    redistribute, ///< Reparte las claves de un grupo B* conservando sus páginas.
    growRoot,     ///< Divide la raíz desbordada y aumenta la altura.
    shrinkRoot,   ///< Promueve al único hijo de la raíz y reduce la altura.
    emptyRoot     ///< Elimina la raíz al borrar el último registro.
};

/**
 * @brief Secuencia de estados antes y después de cada reparación aplicada.
 *
 * Una modificación puede completarse sin generar estados. Si falla la captura,
 * se descartan los estados acumulados y @c complete queda en @c false.
 *
 * @tparam Value Tipo del valor almacenado.
 * @tparam Reference Tipo de la referencia asociada.
 * @see BTree::pushTraced, BTree::removeTraced
 */
template <typename Value, typename Reference>
struct BTreeRebalanceTrace {
    /// @brief Estado completo del árbol en un punto de una reparación.
    struct Frame {
        BTreeRebalance event; ///< Reparación que se está mostrando.
        bool before; ///< Verdadero para el estado previo y falso para el posterior.
        std::size_t from; ///< Número de páginas de origen indicado por la reparación.
        std::size_t to; ///< Número de páginas de destino indicado por la reparación.
        BTreeSnapshot<Value, Reference> snapshot; ///< Copia del árbol para este estado.
        std::vector<std::size_t> affected; ///< Índices en @c snapshot de las páginas resaltadas.
    };

    std::vector<Frame> frames; ///< Pares de estados en el orden de las reparaciones.
    bool complete = true; ///< Indica si se pudieron guardar todos los estados.
};
