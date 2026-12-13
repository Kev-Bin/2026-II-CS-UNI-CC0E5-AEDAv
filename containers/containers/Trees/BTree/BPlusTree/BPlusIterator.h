/**
 * @file BPlusIterator.h
 * @brief Iterador de BPlusTree: recorre la cadena de hojas.
 */
#ifndef __BPLUSITERATOR_H__
#define __BPLUSITERATOR_H__

#include <type_traits>
#include "../../../../Iterator.h"

/**
 * @brief Recorre en orden solo las hojas de un árbol B+.
 *
 * Baja una vez a la hoja más a la izquierda y después avanza por índice
 * dentro de la hoja y por la cadena next() entre hojas, sin pila y sin
 * volver a subir. Nunca pasa por páginas internas, así que no muestra claves
 * de enrutamiento. Las hojas vacías se saltan.
 *
 * @tparam Page    Tipo de página con next() (BPlusPage).
 * @tparam IsConst true para un iterador de solo lectura.
 *
 * @see BPlusTree, BPlusPage, BTreeIterator
 */
template <typename Page, bool IsConst = false>
class BPlusIterator : public Iterator<typename Page::Node, IsConst> {

public:

    using MySelf    = BPlusIterator<Page, IsConst>;                       ///< Alias del propio tipo.
    using Parent    = Iterator<typename Page::Node, IsConst>;             ///< Clase base.
    using PagePtr   = std::conditional_t<IsConst, const Page*, Page*>;    ///< Puntero a página (const si @p IsConst).
    using Parent::set;

private:

    PagePtr m_page  = nullptr;  ///< Hoja actual; nullptr al terminar.
    EntryIndex  m_index = 0;        ///< Índice de la clave actual en @c m_page.

    /// @brief Si el índice pasó el final de la hoja, salta a la siguiente hoja no vacía y actualiza el puntero.
    void settle() {
        while (m_page && m_index >= m_page->size()) {
            m_page  = m_page->next();
            m_index = 0;
        }
        set(m_page ? &(*m_page)[m_index] : nullptr);
    }

public:

    /**
     * @brief Crea un iterador posicionado en el menor valor.
     * @param root Raíz del árbol; con nullptr el iterador equivale a end().
     * @complexity O(altura)
     */
    BPlusIterator(PagePtr root) : Parent(nullptr) {
        if (!root)
            return;

        while (!root->isLeaf())
            root = root->child(0);

        m_page = root;
        settle();
    }

    /**
     * @brief Pre-incremento: avanza al siguiente valor.
     * @return Referencia a este iterador ya avanzado.
     * @complexity O(1) amortizado.
     */
    MySelf& operator++() override {
        if (!this->m_ptr)
            return *this;

        ++m_index;
        settle();
        return *this;
    }
};

#endif // __BPLUSITERATOR_H__
