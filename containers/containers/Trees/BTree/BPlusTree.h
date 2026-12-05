/**
 * @file BPlusTree.h
 * @brief Árbol B+: valores solo en las hojas (enlazadas) y páginas internas de enrutamiento.
 *
 * @code
 * BPlusTree<BPlusTreeAscTraits<int>> arbol(3);
 * for (int v = 1; v <= 8; ++v)
 *     arbol.push(v, v);
 * std::cout << arbol;      // dibujo: las claves internas son copias de enrutamiento
 * arbol.write(std::cout);  // [(1,1),(2,2),...,(8,8)]: recorre la cadena de hojas
 * @endcode
 */
#ifndef __BPLUSTREE_H__
#define __BPLUSTREE_H__

#include <initializer_list>
#include <utility>
#include "BTree.h"
#include "BPlusPage.h"
#include "BPlusIterator.h"

/**
 * @brief Traits para un BPlusTree en orden ascendente.
 *
 * Igual que BTreeAscTraits pero con BPlusIterator, que recorre la cadena de
 * hojas en lugar de hacer un recorrido en orden de todas las páginas.
 *
 * @tparam T     Tipo del valor almacenado.
 * @tparam PageT Tipo de página (debe tener next()).
 */
template <typename T, typename PageT = BPlusPage<T>>
struct BPlusTreeAscTraits : BTreeAscTraits<T, PageT> {
    using ForwardIterator        = BPlusIterator<PageT>;          ///< Iterador mutable por la cadena de hojas.
    using ConstForwardIterator   = BPlusIterator<PageT, true>;    ///< Iterador de solo lectura.
};

/**
 * @brief Traits para un BPlusTree en orden descendente.
 * @tparam T     Tipo del valor almacenado.
 * @tparam PageT Tipo de página (debe tener next()).
 * @see BPlusTreeAscTraits
 */
template <typename T, typename PageT = BPlusPage<T>>
struct BPlusTreeDescTraits : BTreeDescTraits<T, PageT> {
    using ForwardIterator        = BPlusIterator<PageT>;          ///< Iterador mutable por la cadena de hojas.
    using ConstForwardIterator   = BPlusIterator<PageT, true>;    ///< Iterador de solo lectura.
};

/**
 * @brief Árbol B+ de orden @c m.
 *
 * - **Valores solo en hojas**, enlazadas en orden con next(). Las páginas
 *   internas guardan claves de enrutamiento: izquierda ≤ separador ≤ derecha.
 * - **Inserción**: heredada de BTree. Al partir una hoja, BPlusPage::split()
 *   copia al padre la primera clave de la hoja nueva; al partir una página
 *   interna la clave del medio sube como en un árbol B.
 * - **Borrado**: solo en hojas. Si se borra la menor clave de una hoja, el
 *   separador del padre no se actualiza: sigue siendo un enrutador válido,
 *   aunque ese valor ya no esté en ninguna hoja. Los préstamos y fusiones
 *   (BPlusPage::borrow / merge) mantienen la cadena de hojas.
 * - **Recorrido y persistencia**: begin()/end(), write() y read() usan
 *   BPlusIterator, así que solo ven los valores reales de las hojas.
 * - Rango de mínimo/máximo de claves, duplicados por Ref, impresión y
 *   concurrencia: igual que BTree.
 *
 * @tparam Traits BPlusTreeAscTraits<T>, BPlusTreeDescTraits<T> u otros traits
 *         con página BPlusPage e iterador BPlusIterator.
 *
 * @see BTree, BPlusPage, BPlusIterator
 */
template <typename Traits>
class BPlusTree : public BTree<Traits> {

public:

    using Parent        = BTree<Traits>;                 ///< Clase base.
    using Base          = typename Parent::Parent;       ///< Container del que deriva BTree.
    using value_type    = typename Parent::value_type;   ///< Tipo del valor almacenado.
    using Node          = typename Parent::Node;         ///< Clave guardada en las páginas.
    using Page          = typename Parent::Page;         ///< Tipo de página.

protected:

    using Parent::m_comp;
    using Parent::m_pRoot;

    /**
     * @brief Borra el par (value, ref) de las hojas; si la raíz queda vacía, el árbol baja un nivel.
     *
     * Si el par no existe no hace nada.
     *
     * @param value Valor a borrar.
     * @param ref   Referencia del par a borrar.
     * @complexity O(m · log n), más los duplicados de @p value que haya que revisar.
     */
    void internalRemove(const value_type& value, Ref ref) override {
        if (!m_pRoot)
            return;

        removeFrom(value, ref, m_pRoot);

        if (m_pRoot->empty()) {
            Page* old = m_pRoot;
            m_pRoot = old->isLeaf() ? nullptr : old->child(0);
            old->setChild(0, nullptr);
            delete old;
        }
    }

    /**
     * @brief Busca y borra el par en las hojas del subárbol de @p page.
     *
     * Los iguales a @p value pueden estar en los hijos [lo, hi]: @c lo es el
     * primer separador no menor que @p value y @c hi el primero mayor. En una
     * hoja ocupan las posiciones [lo, hi). Al volver repara con fixUnderflow().
     *
     * @param value Valor a borrar.
     * @param ref   Referencia del par a borrar.
     * @param page  Raíz del subárbol.
     * @return true si se borró el par.
     */
    bool removeFrom(const value_type& value, Ref ref, Page* page) {
        size_t hi = page->findPlace(value, m_comp);
        size_t lo = hi;
        while (lo > 0 && !m_comp((*page)[lo - 1].getValue(), value))
            --lo;

        if (page->isLeaf()) {
            for (size_t j = lo; j < hi; ++j)
                if ((*page)[j].getRef() == ref) {
                    page->remove(j);
                    return true;
                }
            return false;
        }

        for (size_t j = lo; j <= hi; ++j)
            if (removeFrom(value, ref, page->child(j))) {
                this->fixUnderflow(page, j);
                return true;
            }

        return false;
    }

    /**
     * @brief Copia profunda de @p another y reconstrucción de la cadena de hojas.
     * @param another Árbol de origen.
     * @return Referencia a este árbol como Container.
     */
    Base& internalCopy(const Parent& another) override {
        Parent::internalCopy(another);
        relinkLeaves();
        return *this;
    }

    /// @brief Vuelve a enlazar todas las hojas en orden (la última queda con next nulo).
    void relinkLeaves() {
        Page* prev = nullptr;
        relink(m_pRoot, prev);

        if (prev)
            prev->setNext(nullptr);
    }

    /**
     * @brief Recorrido en profundidad que enlaza cada hoja con la anterior.
     * @param page Raíz del subárbol a recorrer.
     * @param prev Última hoja visitada; se actualiza al visitar cada hoja.
     */
    static void relink(Page* page, Page*& prev) {
        if (!page)
            return;

        if (page->isLeaf()) {
            if (prev)
                prev->setNext(page);
            prev = page;
            return;
        }

        for (size_t i = 0; i <= page->size(); ++i)
            relink(page->child(i), prev);
    }

public:

    /**
     * @brief Crea un árbol vacío.
     * @param order Orden @c m; valores menores a 3 se ajustan a 3.
     */
    BPlusTree(size_t order = 3) : Parent(order) {}

    /**
     * @brief Copia profunda con su propia cadena de hojas.
     *
     * No delega en el constructor de copia de BTree: dentro de él, la llamada
     * virtual llegaría a BTree::internalCopy y la cadena quedaría sin enlazar.
     *
     * @param another Árbol a copiar.
     */
    BPlusTree(const BPlusTree& another) : Parent(another.order()) { this->copy(another); }

    /// @brief Toma las páginas de @p another, que queda vacío. @param another Árbol de origen.
    BPlusTree(BPlusTree&& another) : Parent(std::move(another)) {}

    /**
     * @brief Asignación por copia profunda.
     * @param another Árbol a copiar.
     * @return Referencia a este árbol.
     */
    BPlusTree& operator=(const BPlusTree& another) {
        this->copy(another);
        return *this;
    }

    /**
     * @brief Crea un árbol e inserta los pares dados, en ese orden.
     * @param values Pares (valor, Ref).
     * @param order  Orden @c m del árbol.
     */
    BPlusTree(std::initializer_list<std::pair<value_type, Ref>> values, size_t order = 3) : Parent(order) {
        for (const auto& [value, ref] : values)
            this->push(value, ref);
    }
};

#endif // __BPLUSTREE_H__
