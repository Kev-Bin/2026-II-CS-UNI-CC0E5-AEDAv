/**
 * @file BStarTree.h
 * @brief Árbol B*: árbol B con páginas llenas al menos en 2/3.
 *
 * @code
 * BStarTree<BStarTreeAscTraits<TX>> arbol(7);   // máx. 6 claves, mín. 4, raíz hasta 8
 * for (TX v = 1; v <= 20; ++v)
 *     arbol.push(v, v);
 * std::cout << arbol;
 * @endcode
 */
#ifndef __BSTARTREE_H__
#define __BSTARTREE_H__

#include <initializer_list>
#include <utility>
#include "../BTree.h"
#include "BStarPage.h"

/// @brief Traits para un BStarTree en orden ascendente.
/// @tparam T     Tipo del valor almacenado.
/// @tparam PageT Tipo de página (debe tener redistribute()).
template <typename T, typename PageT = BStarPage<T>>
struct BStarTreeAscTraits  : BTreeAscTraits<T, PageT> {};

/// @brief Traits para un BStarTree en orden descendente.
/// @tparam T     Tipo del valor almacenado.
/// @tparam PageT Tipo de página (debe tener redistribute()).
template <typename T, typename PageT = BStarPage<T>>
struct BStarTreeDescTraits : BTreeDescTraits<T, PageT> {};

/**
 * @brief Árbol B* de orden @c m.
 *
 * Con @c n = m - 1 claves máximas por página:
 * - **Mínimo**: ⌊2n/3⌋ claves por página. Es exactamente 2/3 cuando @c n es
 *   múltiplo de 3 (órdenes 4, 7, 10...). Cualquier orden ≥ 3 funciona porque
 *   los tamaños se reparten parejo.
 * - **Raíz**: admite hasta 2 · mínimo claves; por eso se crea con orden
 *   rootOrder(). Al desbordar se parte en 2 páginas al mínimo (1 → 2).
 * - **Inserción**: si un hijo desborda se reparte con un hermano que tenga
 *   espacio (2 → 2). Si ambos hermanos están llenos, los 2 nodos más su
 *   separador se convierten en 3 nodos y suben 2 separadores (2 → 3).
 * - **Borrado**: si un hijo queda bajo el mínimo pide a un hermano con
 *   claves de sobra (2 → 2, o 3 → 3 en una ventana de tres). Si nadie puede
 *   prestar, 3 nodos más 2 separadores pasan a ser 2 nodos (3 → 2). Bajo la
 *   raíz con 2 hijos se fusionan en 1 y el árbol baja un nivel (2 → 1).
 *
 * Búsqueda, borrado por (valor, Ref), reemplazo por predecesor, iterador,
 * impresión y concurrencia vienen de BTree. Todos los casos se resuelven con
 * BStarPage::redistribute().
 *
 * @tparam Traits BStarTreeAscTraits<T>, BStarTreeDescTraits<T> u otro
 *         BTreeTraits cuya página tenga redistribute().
 *
 * @see BTree, BStarPage
 */
template <typename Traits>
class BStarTree : public BTree<Traits> {

public:

    using Parent        = BTree<Traits>;                 ///< Clase base.
    using value_type    = typename Parent::value_type;   ///< Tipo del valor almacenado.
    using Node          = typename Parent::Node;         ///< Clave guardada en las páginas.
    using Page          = typename Parent::Page;         ///< Tipo de página.

protected:

    using Parent::m_comp;
    using Parent::m_order;
    using Parent::m_pRoot;

    /**
     * @brief Inserta el par (value, ref); si la raíz supera 2 · mínimo claves la parte en dos.
     * @param value Valor a insertar.
     * @param ref   Referencia asociada.
     * @complexity O(m · log n)
     */
    void internalPush(const value_type& value, Ref ref) override {
        if (!m_pRoot)
            m_pRoot = new Page(rootOrder());

        pushInto(value, ref, m_pRoot);

        // Raiz con 2 * min + 1 claves: se parte en 2 hojas/ramas de min claves.
        if (m_pRoot->isOverflow()) {
            this->traceRepair(BTreeRebalance::growRoot, nullptr, 0, 1, 2, [&] {
                Page* root = new Page(rootOrder(), false);
                root->setChild(0, m_pRoot);
                root->redistribute(0, 1, 2, m_order);
                m_pRoot = root;
            });
        }
    }

    /**
     * @brief Baja hasta la hoja e inserta; al volver repara los hijos desbordados.
     * @param value Valor a insertar.
     * @param ref   Referencia asociada.
     * @param page  Página actual del descenso.
     */
    void pushInto(const value_type& value, Ref ref, Page* page) {
        EntryIndex i = page->findPlace(value, m_comp);

        if (page->isLeaf()) {
            page->insert(i, Node(value, ref));
            return;
        }

        pushInto(value, ref, page->child(i));

        if (page->child(i)->size() > maxKeys())
            fixOverflow(page, i);
    }

    /**
     * @brief Repara el hijo @p i, que tiene una clave de más.
     *
     * Reparte con el hermano izquierdo si tiene espacio; si no, con el
     * derecho; si ambos están llenos, split 2 → 3 con el hermano derecho (o
     * con el izquierdo si @p i es el último hijo).
     *
     * @param parent Página padre.
     * @param i      Índice del hijo desbordado.
     */
    void fixOverflow(Page* parent, EntryIndex i) {
        EntryCount n = maxKeys();

        if (i > 0 && parent->child(i - 1)->size() < n)
            redistribute(parent, i - 1, 2, 2, m_order);
        else if (i < parent->size() && parent->child(i + 1)->size() < n)
            redistribute(parent, i, 2, 2, m_order);
        else
            redistribute(parent, i < parent->size() ? i : i - 1, 2, 3, m_order);
    }

    /**
     * @brief Repara el hijo @p i si quedó bajo minKeys().
     *
     * En orden: préstamo de un hermano adyacente con claves de sobra (2 → 2);
     * si el padre tiene al menos 3 hijos, ventana de 3 que contiene a @p i
     * (3 → 3 si alcanzan para 3 páginas al mínimo, si no 3 → 2); si el padre
     * solo tiene 2 hijos, fusión 2 → 1 (con rootOrder() bajo la raíz, porque
     * la página fusionada será la nueva raíz).
     *
     * @param parent Página padre.
     * @param i      Índice del hijo a reparar.
     */
    void fixUnderflow(Page* parent, EntryIndex i) override {
        EntryCount min = minKeys();

        if (parent->child(i)->size() >= min)
            return;

        if (i > 0 && parent->child(i - 1)->size() > min) {
            redistribute(parent, i - 1, 2, 2, m_order);
            return;
        }

        if (i < parent->size() && parent->child(i + 1)->size() > min) {
            redistribute(parent, i, 2, 2, m_order);
            return;
        }

        // Al menos 3 hijos: ventana de 3 que contiene a i. Si entre los 3
        // alcanzan para 3 paginas al minimo se reparte; si no, 3 -> 2.
        if (parent->size() >= 2) {
            EntryIndex w = i == 0 ? 0 : (i == parent->size() ? i - 2 : i - 1);
            EntryCount total = 0;

            for (EntryIndex k = w; k < w + 3; ++k)
                total += parent->child(k)->size();

            redistribute(parent, w, 3, total >= 3 * min ? 3 : 2, m_order);
            return;
        }

        // Solo 2 hijos (padre = raiz con 1 clave, u orden 3): 2 -> 1. Bajo la
        // raiz la pagina fusionada sera la nueva raiz, asi que usa rootOrder.
        redistribute(parent, 0, 2, 1, parent == m_pRoot ? rootOrder() : m_order);
    }

    /**
     * @brief Redistribuye páginas hermanas y registra el tipo de cambio estructural.
     * @param parent Página que contiene a los hermanos.
     * @param first Índice del primer hijo del grupo.
     * @param from Número de hijos antes de la redistribución.
     * @param to Número de hijos después de la redistribución.
     * @param order Orden de las páginas resultantes.
     */
    void redistribute(Page* parent, EntryIndex first, PageCount from, PageCount to, Order order) {
        auto event = BTreeRebalance::redistribute;
        if (from < to)
            event = BTreeRebalance::split;
        else if (from > to)
            event = BTreeRebalance::merge;
        this->traceRepair(event, parent, first, from, to, [&] {
            return parent->redistribute(first, from, to, order);
        });
    }

public:

    /**
     * @brief Crea un árbol vacío.
     * @param order Orden @c m; valores menores a 3 se ajustan a 3.
     */
    BStarTree(Order order = 3) : Parent(order) {}

    /// @brief Copia profunda. @param another Árbol a copiar.
    BStarTree(const BStarTree& another) : Parent(another) {}

    /// @brief Toma las páginas de @p another, que queda vacío. @param another Árbol de origen.
    BStarTree(BStarTree&& another) : Parent(std::move(another)) {}

    /**
     * @brief Asignación por copia profunda.
     * @param another Árbol a copiar.
     * @return Referencia a este árbol.
     */
    BStarTree& operator=(const BStarTree& another) {
        this->copy(another);
        return *this;
    }

    /**
     * @brief Crea un árbol e inserta los pares dados, en ese orden.
     * @param values Pares (valor, Ref).
     * @param order  Orden @c m del árbol.
     */
    BStarTree(std::initializer_list<std::pair<value_type, Ref>> values, Order order = 3) : Parent(order) {
        for (const auto& [value, ref] : values)
            this->push(value, ref);
    }

    /// @brief Máximo de claves de una página que no es raíz (@c m - 1). @return El máximo.
    EntryCount maxKeys()    const { return m_order - 1; }
    /// @brief Mínimo de claves de una página que no es raíz: ⌊2(m-1)/3⌋. @return El mínimo.
    EntryCount minKeys()    const { return 2 * (m_order - 1) / 3; }
    /// @brief Orden de la página raíz: admite hasta 2 · minKeys() claves. @return 2 · minKeys() + 1.
    Order rootOrder()  const { return 2 * minKeys() + 1; }
};

#endif // __BSTARTREE_H__
