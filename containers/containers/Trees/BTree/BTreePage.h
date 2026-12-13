/**
 * @file BTreePage.h
 * @brief Página (nodo) de un árbol B: arreglo ordenado de claves e hijos.
 *
 * Define BTreePage, la pieza básica sobre la que se construyen BTree,
 * BStarTree (con BStarPage) y BPlusTree (con BPlusPage). La página sabe
 * insertar y quitar claves por posición y ejecutar las operaciones locales
 * de rebalanceo de un árbol B clásico: split(), merge() y borrow(). Las
 * decisiones de cuándo aplicarlas las toma el árbol.
 */
#ifndef __BTREEPAGE_H__
#define __BTREEPAGE_H__

#include <type_traits>
#include <utility>
#include "../../../GeneralNode.h"
#include "../../vector.h"
#include "../../../../types.h"

/**
 * @brief Página de un árbol B de orden @c m.
 *
 * - Guarda hasta @c m - 1 claves ordenadas (GeneralNode: valor + Ref) y, si no
 *   es hoja, @c size() + 1 hijos.
 * - Reserva espacio para @c m claves y @c m + 1 hijos: así puede quedar
 *   desbordada temporalmente (una clave de más) hasta que el padre la parta.
 * - El hijo @c i contiene las claves entre la clave @c i-1 y la clave @c i.
 * - Es dueña de sus hijos: el destructor los libera recursivamente.
 * - Las operaciones ilegales (índices fuera de rango, insertar en una página
 *   ya desbordada, etc.) se ignoran sin lanzar excepciones.
 *
 * @tparam T       Tipo del valor almacenado.
 * @tparam Derived Tipo de la página derivada (CRTP), o @c void si se usa
 *                 BTreePage directamente. Con él, hijos, copias y split()
 *                 crean páginas del tipo derivado (BStarPage, BPlusPage).
 *
 * @see BTree, BStarPage, BPlusPage
 */
template <typename T, typename Derived = void>
class BTreePage {

public:

    using value_type    = T;                ///< Tipo del valor almacenado.
    using Node          = GeneralNode<T>;   ///< Clave guardada: valor + referencia.
    /// Tipo real de la página: @c Derived, o BTreePage si @c Derived es @c void.
    using MySelf        = std::conditional_t<std::is_void_v<Derived>, BTreePage, Derived>;

protected:

    Order m_order      = 0;        ///< Orden @c m: máximo @c m - 1 claves y @c m hijos.
    EntryCount m_size       = 0;        ///< Cantidad de claves almacenadas.
    bool m_leaf         = true;     ///< true si la página no tiene hijos.
    Node* m_data        = nullptr;  ///< Claves ordenadas (capacidad @c m_order).
    MySelf** m_children = nullptr;  ///< Hijos (capacidad @c m_order + 1); nulos en una hoja.

public:

    /**
     * @brief Crea una página vacía.
     * @param order Orden de la página; valores menores a 3 se ajustan a 3.
     * @param leaf  true para una hoja, false para una página interna.
     * @complexity O(m)
     */
    BTreePage(Order order, bool leaf = true) : m_order(order < 3 ? 3 : order), m_leaf(leaf) {
        m_data = new Node[m_order];
        m_children  = new MySelf*[m_order + 1]();
    }

    /**
     * @brief Copia profunda: duplica las claves y todo el subárbol.
     * @param another Página a copiar.
     * @complexity O(n) en la cantidad de claves del subárbol.
     */
    BTreePage(const BTreePage& another) : m_order(another.m_order), m_size(another.m_size), m_leaf(another.m_leaf) {
        m_data = new Node[m_order];
        m_children  = new MySelf*[m_order + 1]();

        for (EntryIndex i = 0; i < m_size; ++i)
            m_data[i] = another.m_data[i];

        if (!m_leaf)
            for (EntryIndex i = 0; i <= m_size; ++i)
                if (another.m_children[i])
                    m_children[i] = new MySelf(*another.m_children[i]);
    }

    /**
     * @brief Mueve los arreglos de @p another; esta queda vacía y sin memoria.
     * @param another Página de origen.
     * @complexity O(1)
     */
    BTreePage(BTreePage&& another) : m_order(another.m_order), m_size(another.m_size), m_leaf(another.m_leaf), m_data(another.m_data), m_children(another.m_children) {
        another.m_size = 0;
        another.m_data = nullptr;
        another.m_children  = nullptr;
    }

    /**
     * @brief Asignación por copia e intercambio (copy-and-swap).
     * @param another Página a asignar (recibida por valor).
     * @return Referencia a esta página.
     */
    BTreePage& operator=(BTreePage another) {
        std::swap(m_order, another.m_order);
        std::swap(m_size,another.m_size);
        std::swap(m_leaf, another.m_leaf);
        std::swap(m_data, another.m_data);
        std::swap(m_children, another.m_children);
        return *this;
    }

    /// @brief Libera las claves y, recursivamente, todos los hijos.
    virtual ~BTreePage() {
        if (m_children)
            for (EntryIndex i = 0; i <= m_size; ++i)
                delete m_children[i];

        delete[] m_children;
        delete[] m_data;
    }

    /// @brief Orden @c m de la página. @return El orden.
    Order order()      const { return m_order; }
    /// @brief Cantidad de claves. @return El número de claves.
    EntryCount size()       const { return m_size; }

    /// @brief Indica si la página no tiene claves. @return true si está vacía.
    bool empty()        const { return m_size == 0; }
    /// @brief Indica si la página es una hoja. @return true si no tiene hijos.
    bool isLeaf()       const { return m_leaf; }

    /// @brief Indica si hay más claves que el máximo (@c m - 1). @return true si desborda.
    bool isOverflow()   const { return m_size > m_order - 1; }
    /// @brief Indica si hay menos claves que el mínimo de un árbol B (⌈m/2⌉ - 1). @return true si está bajo el mínimo.
    bool isUnderflow()  const { return m_size < (m_order + 1) / 2 - 1; }

    /**
     * @brief Hijo @p i.
     * @param i Índice del hijo (0..size()).
     * @return El hijo, o nullptr si @p i está fuera de rango o la página es hoja.
     */
    MySelf*         child(EntryIndex i)         { return i <= m_size ? m_children[i] : nullptr; }
    /// @copydoc child(EntryIndex)
    const MySelf*   child(EntryIndex i) const   { return i <= m_size ? m_children[i] : nullptr; }

    /**
     * @brief Clave en la posición @p i (sin control de rango).
     * @param i Índice de la clave (0..size()-1).
     * @return Referencia a la clave.
     */
    Node&       operator[](EntryIndex i)        { return m_data[i]; }
    /// @copydoc operator[](EntryIndex)
    const Node& operator[](EntryIndex i) const  { return m_data[i]; }

    /**
     * @brief Reemplaza el hijo @p i sin liberar el anterior.
     *
     * Se ignora si @p i está fuera de rango o si la página es hoja.
     *
     * @param i    Índice del hijo (0..size()).
     * @param page Nueva página hija (puede ser nullptr).
     */
    void setChild(EntryIndex i, MySelf* page) {
        if (i > m_size || m_leaf)
            return;

        m_children[i] = page;
    }

    /**
     * @brief Búsqueda binaria de la posición de @p value (upper bound).
     *
     * Devuelve la primera posición cuya clave es estrictamente "mayor" que
     * @p value según @p comp. Con duplicados, el nuevo valor queda después de
     * los iguales, conservando el orden de llegada. En una página interna es
     * también el índice del hijo por el que se debe bajar.
     *
     * @tparam Compare Comparador estricto (p. ej. std::less).
     * @param value Valor buscado.
     * @param comp  Comparador del árbol.
     * @return Posición en 0..size().
     * @complexity O(log m)
     */
    template <typename Compare>
    EntryIndex findPlace(const value_type& value, const Compare& comp) const {
        EntryIndex l = 0, r = m_size;

        while (l < r) {
            EntryIndex mid = l + (r - l) / 2;
            if (comp(value, m_data[mid].getValue()))
                r = mid;
            else
                l = mid + 1;
        }
        return l;
    }

    /**
     * @brief Inserta una clave en la posición @p i junto con un hijo.
     *
     * Se ignora si @p i está fuera de rango, si la página ya está desbordada
     * o si se intenta colgar un hijo de una hoja.
     *
     * @param i     Posición de la nueva clave (0..size()).
     * @param node  Clave a insertar.
     * @param child Hijo que acompaña a la clave (nullptr en hojas).
     * @param left  false: el hijo queda a la derecha de la clave (índice
     *              @p i + 1); true: queda a la izquierda (índice @p i).
     * @complexity O(m)
     */
    void insert(EntryIndex i, const Node& node, MySelf* child = nullptr, bool left = false) {
        if (i > m_size || isOverflow() || (m_leaf && child))
            return;

        EntryIndex c = left ? i : i + 1;

        for (EntryIndex j = m_size; j > i; --j)
            m_data[j] = m_data[j - 1];

        for (EntryIndex j = m_size + 1; j > c; --j)
            m_children[j] = m_children[j - 1];

        m_data[i] = node;
        m_children[c] = child;
        ++m_size;
    }

    /**
     * @brief Quita la clave @p i y uno de sus hijos adyacentes.
     *
     * El hijo quitado no se libera: quien llama decide qué hacer con él.
     *
     * @param i    Posición de la clave (0..size()-1).
     * @param left false: se quita el hijo derecho (@p i + 1); true: el
     *             izquierdo (@p i).
     * @return La clave quitada, o un Node por defecto si @p i no existe.
     * @complexity O(m)
     */
    Node remove(EntryIndex i, bool left = false) {
        if (i >= m_size)
            return Node();

        EntryIndex c   = left ? i : i + 1;
        Node out = m_data[i];

        for (EntryIndex j = i; j + 1 < m_size; ++j)
            m_data[j] = m_data[j + 1];
        for (EntryIndex j = c; j < m_size; ++j)
            m_children[j] = m_children[j + 1];

        m_children[m_size] = nullptr;
        --m_size;
        return out;
    }

    /**
     * @brief Parte el hijo @p i, que está desbordado (split de árbol B).
     *
     * El hijo conserva las claves menores, una página nueva recibe las
     * mayores (con sus hijos) y la clave del medio sube a esta página como
     * separador entre ambas. Se ignora si esta página es hoja o está
     * desbordada, o si el hijo no existe o no está desbordado.
     *
     * @param i Índice del hijo a partir.
     * @complexity O(m)
     */
    void split(EntryIndex i) {
        if (m_leaf || i > m_size || isOverflow() || !m_children[i] || !m_children[i]->isOverflow())
            return;

        MySelf* left = m_children[i];
        EntryIndex  mid = m_order / 2;
        MySelf* right = new MySelf(m_order, left->m_leaf);

        right->m_size = left->m_size - mid - 1;
        for (EntryIndex j = 0; j < right->m_size; ++j)
            right->m_data[j] = std::move(left->m_data[mid + 1 + j]);

        for (EntryIndex j = 0; j <= right->m_size; ++j)
            right->m_children[j] = std::exchange(left->m_children[mid + 1 + j], nullptr);

        left->m_size = mid;
        insert(i, left->m_data[mid], right);
    }

    /**
     * @brief Fusiona los hijos @p i e @p i + 1 bajando el separador @p i.
     *
     * El hijo izquierdo queda con sus claves, el separador y las claves del
     * derecho; el derecho se libera. Se ignora si el resultado no cabe en una
     * página o si @p i no es un separador válido.
     *
     * @param i Índice del separador entre los dos hijos.
     * @complexity O(m)
     */
    void merge(EntryIndex i) {
        if (m_leaf || i >= m_size)
            return;

        MySelf& left  = *m_children[i];
        MySelf& right = *m_children[i + 1];

        if (left.m_size + 1 + right.m_size > m_order - 1)
            return;

        left.m_data[left.m_size] = remove(i);

        for (EntryIndex j = 0; j < right.m_size; ++j)
            left.m_data[left.m_size + 1 + j] = std::move(right.m_data[j]);

        for (EntryIndex j = 0; j <= right.m_size; ++j)
            left.m_children[left.m_size + 1 + j] = std::exchange(right.m_children[j], nullptr);

        left.m_size  += 1 + right.m_size;
        right.m_size  = 0;
        delete &right;
    }

    /**
     * @brief Presta una clave al hijo @p i desde un hermano (rotación).
     *
     * El separador baja al hijo @p i y la clave extrema del hermano sube a
     * ocupar su lugar; el hijo extremo del hermano se mueve con ella.
     *
     * @param i    Índice del hijo que recibe la clave.
     * @param left true: presta el hermano izquierdo; false: el derecho.
     * @return true si se prestó; false si no hay hermano de ese lado o si el
     *         hermano quedaría bajo el mínimo.
     * @complexity O(m)
     */
    bool borrow(EntryIndex i, bool left) {
        if (m_leaf || i > m_size || (left && i == 0) || (!left && i == m_size))
            return false;

        MySelf* child   = m_children[i];
        MySelf* sibling = m_children[left ? i - 1 : i + 1];
        if (sibling->m_size <= (m_order + 1) / 2 - 1)
            return false;

        if (left) {
            MySelf* moved   = sibling->m_children[sibling->m_size];
            Node    up      = sibling->remove(sibling->m_size - 1);

            child->insert(0, m_data[i - 1], moved, true);
            m_data[i - 1] = std::move(up);
        } else {
            MySelf* moved   = sibling->m_children[0];
            Node    up      = sibling->remove(0, true);

            child->insert(child->m_size, m_data[i], moved);
            m_data[i] = std::move(up);
        }
        return true;
    }
};

#endif // __BTREEPAGE_H__
