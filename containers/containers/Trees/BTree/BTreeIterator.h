/**
 * @file BTreeIterator.h
 * @brief Iterador en orden (in-order) para BTree y BStarTree.
 */
#ifndef __BTREEITERATOR_H__
#define __BTREEITERATOR_H__

#include <type_traits>
#include "../../../Iterator.h"
#include "../../vector.h"

/**
 * @brief Recorre todas las claves de un árbol B en orden.
 *
 * Usa una pila explícita (Vector) de pares (página, índice de la próxima
 * clave a visitar en esa página) en lugar de recursión:
 * - En una hoja avanza por índice.
 * - Tras una clave de una página interna baja al primer elemento del hijo
 *   siguiente.
 * - Al terminar una hoja retoma la página guardada en la pila.
 *
 * El recorrido termina cuando el puntero actual es nullptr, que es lo que
 * devuelve end().
 *
 * @tparam Page    Tipo de página (BTreePage, BStarPage...).
 * @tparam IsConst true para un iterador de solo lectura.
 *
 * @see BTree, BPlusIterator
 */
template <typename Page, bool IsConst = false>
class BTreeIterator : public Iterator<typename Page::Node, IsConst> {

public:

    using MySelf        = BTreeIterator<Page, IsConst>;                       ///< Alias del propio tipo.
    using Parent        = Iterator<typename Page::Node, IsConst>;             ///< Clase base.
    using value_type    = typename Parent::value_type;                        ///< Tipo de nodo apuntado.
    using PagePtr       = std::conditional_t<IsConst, const Page*, Page*>;    ///< Puntero a página (const si @p IsConst).
    using Parent::set;

private:

    Vector<PagePtr> m_stack;            ///< Pares (página, índice) pendientes de visitar.
    PagePtr m_page  = nullptr;          ///< Página de la clave actual.
    EntryIndex m_index = 0;                 ///< Índice de la clave actual en @c m_page.

public:

    /**
     * @brief Crea un iterador posicionado en la menor clave.
     * @param root Raíz del árbol; con nullptr el iterador equivale a end().
     * @complexity O(altura)
     */
    BTreeIterator(PagePtr root) : Parent(nullptr) { if (root) descendFirst(root); }

    /**
     * @brief Pre-incremento: avanza a la siguiente clave en orden.
     * @return Referencia a este iterador ya avanzado.
     * @complexity O(1) amortizado; O(altura) en el peor caso.
     */
    MySelf& operator++() override {
        if (!this->m_ptr) return *this;

        if (!m_page->isLeaf()) {
            EntryIndex next = m_index + 1;
            PagePtr sub = m_page->child(next);

            if (next < m_page->size())
                m_stack.pushBack(m_page, next);

            descendFirst(sub);
            return *this;
        }

        if (++m_index < m_page->size()) {
            set(&(*m_page)[m_index]);
            return *this;
        }

        if (m_stack.empty()) {
            m_page = nullptr;
            set(nullptr);
            return *this;
        }

        auto top = m_stack.pop_back();

        m_page = top.getValue();
        m_index = top.getRef();
        set(&(*m_page)[m_index]);
        return *this;
    }

private:

    /**
     * @brief Baja por los primeros hijos hasta la hoja más a la izquierda.
     *
     * Apila cada página interna visitada con índice 0 y deja el iterador en
     * la primera clave de la hoja.
     *
     * @param page Página desde donde bajar.
     */
    void descendFirst(PagePtr page) {
        while (!page->isLeaf()) {
            m_stack.pushBack(page, 0);
            page = page->child(0);
        }

        m_page  = page;
        m_index = 0;
        set(&(*page)[0]);
    }
};

#endif // __BTREEITERATOR_H__
