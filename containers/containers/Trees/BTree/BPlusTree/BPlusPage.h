/**
 * @file BPlusPage.h
 * @brief Página de un árbol B+: valores solo en hojas y hojas enlazadas.
 */
#ifndef __BPLUSPAGE_H__
#define __BPLUSPAGE_H__

#include <type_traits>
#include <utility>
#include "../BTreePage.h"

/**
 * @brief Página de BPlusTree.
 *
 * - Las hojas guardan todos los valores y se enlazan con next() en orden.
 * - Las páginas internas solo guardan claves de enrutamiento: todo lo del
 *   hijo izquierdo es ≤ separador ≤ todo lo del hijo derecho.
 * - split(), merge() y borrow() **ocultan** a los de BTreePage: con hojas
 *   aplican la versión B+ y con páginas internas delegan en la del árbol B.
 *   Como BTree llama a esos métodos sobre el tipo @c Page de sus traits,
 *   BTree::internalPush y BTree::fixUnderflow usan esta versión sin
 *   necesidad de métodos virtuales.
 *
 * @tparam T       Tipo del valor almacenado.
 * @tparam Derived Tipo de una página derivada (CRTP), o @c void.
 *
 * @see BPlusTree, BPlusIterator, BTreePage
 */
template <typename T, typename Derived = void>
class BPlusPage : public BTreePage<T, std::conditional_t<std::is_void_v<Derived>, BPlusPage<T, Derived>, Derived>> {

public:

    /// Clase base.
    using Parent    = BTreePage<T, std::conditional_t<std::is_void_v<Derived>, BPlusPage<T, Derived>, Derived>>;
    using Node      = typename Parent::Node;     ///< Clave guardada: valor + referencia.
    using MySelf    = typename Parent::MySelf;   ///< Tipo real de la página.

protected:

    MySelf* m_next = nullptr;   ///< Siguiente hoja en orden; nullptr en la última y en páginas internas.

public:

    /**
     * @brief Crea una página vacía.
     * @param order Orden de la página.
     * @param leaf  true para una hoja.
     */
    BPlusPage(Order order, bool leaf = true) : Parent(order, leaf) {}

    /**
     * @brief Copia profunda del subárbol, con @c next en nullptr.
     *
     * La copia no conoce a sus hojas vecinas: BPlusTree vuelve a enlazar
     * la cadena después de copiar.
     *
     * @param another Página a copiar.
     */
    BPlusPage(const BPlusPage& another) : Parent(another) {}

    /// @brief Mueve los arreglos y el enlace @c next de @p another. @param another Página de origen.
    BPlusPage(BPlusPage&& another) : Parent(std::move(another)), m_next(std::exchange(another.m_next, nullptr)) {}

    /**
     * @brief Asignación por copia e intercambio (incluye @c next).
     * @param another Página a asignar (recibida por valor).
     * @return Referencia a esta página.
     */
    BPlusPage& operator=(BPlusPage another) {
        Parent::operator=(std::move(another));
        std::swap(m_next, another.m_next);
        return *this;
    }

    /// @brief Siguiente hoja en orden. @return La hoja, o nullptr si es la última.
    MySelf*         next()                  { return m_next; }
    /// @copydoc next()
    const MySelf*   next() const            { return m_next; }
    /// @brief Cambia la siguiente hoja. @param page Nueva siguiente hoja (o nullptr).
    void            setNext(MySelf* page)   { m_next = page; }

    /**
     * @brief Parte el hijo @p i, que está desbordado.
     *
     * Si el hijo es una **hoja** (split B+): la hoja conserva ⌈k/2⌉ claves,
     * una hoja nueva recibe el resto, se inserta en la cadena justo después
     * de la original y la primera clave de la hoja nueva se **copia** al
     * padre como separador (la clave sigue en la hoja).
     *
     * Si el hijo es **interno**, se usa BTreePage::split(): la clave del medio
     * sube y sale de la página.
     *
     * Se ignora en los mismos casos que BTreePage::split().
     *
     * @param i Índice del hijo a partir.
     * @complexity O(m)
     */
    void split(EntryIndex i) {
        if (this->m_leaf || i > this->m_size || this->isOverflow())
            return;

        MySelf* left = this->m_children[i];
        if (!left || !left->isOverflow())
            return;

        if (!left->m_leaf) {
            Parent::split(i);
            return;
        }

        EntryCount keep  = left->m_size - left->m_size / 2;
        MySelf* right = new MySelf(this->m_order, true);

        right->m_size = left->m_size - keep;
        for (EntryIndex j = 0; j < right->m_size; ++j)
            right->m_data[j] = std::move(left->m_data[keep + j]);

        left->m_size  = keep;
        right->m_next = left->m_next;
        left->m_next  = right;

        this->insert(i, right->m_data[0], right);
    }

    /**
     * @brief Fusiona los hijos @p i e @p i + 1.
     *
     * Si son **hojas**: se concatenan, el separador se descarta (no baja,
     * porque no es un valor) y la hoja izquierda hereda el @c next de la
     * derecha, que se libera. Si son **internos**, se usa BTreePage::merge().
     *
     * Se ignora si el resultado no cabe en una página.
     *
     * @param i Índice del separador entre los dos hijos.
     * @complexity O(m)
     */
    void merge(EntryIndex i) {
        if (this->m_leaf || i >= this->m_size)
            return;

        MySelf* left  = this->m_children[i];
        MySelf* right = this->m_children[i + 1];

        if (!left->m_leaf) {
            Parent::merge(i);
            return;
        }

        if (left->m_size + right->m_size > this->m_order - 1)
            return;

        for (EntryIndex j = 0; j < right->m_size; ++j)
            left->m_data[left->m_size + j] = std::move(right->m_data[j]);

        left->m_size += right->m_size;
        left->m_next  = right->m_next;

        this->remove(i);
        right->m_size = 0;
        delete right;
    }

    /**
     * @brief Presta una clave al hijo @p i desde un hermano.
     *
     * Si son **hojas**: se mueve la clave extrema del hermano y el separador
     * del padre pasa a ser la nueva primera clave de la hoja derecha. Si son
     * **internos**, se usa BTreePage::borrow() (rotación por el padre).
     *
     * @param i    Índice del hijo que recibe la clave.
     * @param left true: presta el hermano izquierdo; false: el derecho.
     * @return true si se prestó; false si no hay hermano de ese lado o si el
     *         hermano quedaría bajo el mínimo.
     * @complexity O(m)
     */
    bool borrow(EntryIndex i, bool left) {
        if (this->m_leaf || i > this->m_size || (left && i == 0) || (!left && i == this->m_size))
            return false;

        MySelf* child = this->m_children[i];

        if (!child->m_leaf)
            return Parent::borrow(i, left);

        MySelf* sibling = this->m_children[left ? i - 1 : i + 1];
        if (sibling->m_size <= (this->m_order + 1) / 2 - 1)
            return false;

        if (left) {
            child->insert(0, sibling->remove(sibling->m_size - 1));
            this->m_data[i - 1] = child->m_data[0];
        } else {
            child->insert(child->m_size, sibling->remove(0));
            this->m_data[i] = sibling->m_data[0];
        }
        return true;
    }
};

#endif // __BPLUSPAGE_H__
