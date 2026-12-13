/**
 * @file BStarPage.h
 * @brief Página de un árbol B*: BTreePage con redistribución entre hermanos.
 */
#ifndef __BSTARPAGE_H__
#define __BSTARPAGE_H__

#include <type_traits>
#include <utility>
#include "../BTreePage.h"

/**
 * @brief Página de BStarTree.
 *
 * Agrega a BTreePage una sola operación, redistribute(), que reparte de
 * forma pareja las claves de varios hijos consecutivos. Con ella el árbol
 * implementa todos los casos del B*:
 *
 * | Caso                               | from → to |
 * |------------------------------------|-----------|
 * | Préstamo entre dos hermanos        | 2 → 2     |
 * | Split del B* (2 llenos → 3)        | 2 → 3     |
 * | Préstamo entre tres hermanos       | 3 → 3     |
 * | Fusión del B* (3 → 2)              | 3 → 2     |
 * | Split de la raíz                   | 1 → 2     |
 * | Fusión bajo la raíz                | 2 → 1     |
 *
 * @tparam T       Tipo del valor almacenado.
 * @tparam Derived Tipo de una página derivada (CRTP), o @c void. Se reenvía
 *                 a BTreePage (mismo patrón que AVLTreeNode).
 *
 * @see BStarTree, BTreePage
 */
template <typename T, typename Derived = void>
class BStarPage : public BTreePage<T, std::conditional_t<std::is_void_v<Derived>, BStarPage<T, Derived>, Derived>> {

public:

    /// Clase base.
    using Parent    = BTreePage<T, std::conditional_t<std::is_void_v<Derived>, BStarPage<T, Derived>, Derived>>;
    using Node      = typename Parent::Node;     ///< Clave guardada: valor + referencia.
    using MySelf    = typename Parent::MySelf;   ///< Tipo real de la página.

    /**
     * @brief Crea una página vacía.
     * @param order Orden de la página (capacidad @c order - 1 claves).
     * @param leaf  true para una hoja.
     */
    BStarPage(Order order, bool leaf = true) : Parent(order, leaf) {}
    /// @brief Copia profunda del subárbol. @param another Página a copiar.
    BStarPage(const BStarPage& another) : Parent(another) {}
    /// @brief Mueve los arreglos de @p another. @param another Página de origen.
    BStarPage(BStarPage&& another) : Parent(std::move(another)) {}

    /**
     * @brief Asignación por copia e intercambio.
     * @param another Página a asignar (recibida por valor).
     * @return Referencia a esta página.
     */
    BStarPage& operator=(BStarPage another) {
        Parent::operator=(std::move(another));
        return *this;
    }

    /**
     * @brief Reparte parejo los hijos [@p first, @p first + @p from) en @p to páginas nuevas.
     *
     * 1. **Juntar**: recorre los hijos de origen en orden y junta sus claves,
     *    intercalando los @p from - 1 separadores de esta página. El resultado
     *    queda ordenado (es el recorrido en orden de ese tramo).
     * 2. Corre las claves e hijos siguientes de esta página para dejar lugar a
     *    @p to - 1 separadores y @p to hijos.
     * 3. **Repartir**: crea @p to páginas de orden @p order; cada una recibe
     *    ⌊k/to⌋ claves (las primeras, una más si sobra) y entre página y
     *    página un separador vuelve a esta página. Los hijos se cortan en los
     *    mismos puntos.
     *
     * Las páginas de origen se liberan. Es responsabilidad del árbol que los
     * tamaños resultantes cumplan sus reglas; aquí solo se rechazan las
     * llamadas que romperían la estructura.
     *
     * @param first Índice del primer hijo de origen.
     * @param from  Cantidad de hijos de origen (≥ 1).
     * @param to    Cantidad de páginas resultantes (≥ 1).
     * @param order Orden de las páginas nuevas (el del árbol o el de la raíz).
     * @return false si es hoja, los índices son inválidos, no hay claves
     *         suficientes para @p to - 1 separadores o el resultado no cabe.
     * @complexity O(k), con k la cantidad de claves involucradas.
     */
    bool redistribute(EntryIndex first, PageCount from, PageCount to, Order order) {
        if (this->m_leaf || from == 0 || to == 0 || first + from > this->m_size + 1)
            return false;

        EntryCount keys = from - 1;
        for (EntryIndex j = 0; j < from; ++j)
            keys += this->m_children[first + j]->m_size;

        if (keys + 1 < to)
            return false;

        EntryCount newSize = this->m_size + to - from;
        EntryCount inPages = keys - (to - 1);
        if (newSize > this->m_order || (inPages + to - 1) / to > order)
            return false;

        bool    leaf = this->m_children[first]->m_leaf;
        Node*   pool = new Node[keys];
        MySelf** subs = new MySelf*[keys + 1]();
        EntryIndex  p = 0, s = 0;

        for (EntryIndex j = 0; j < from; ++j) {
            MySelf* page = this->m_children[first + j];

            for (EntryIndex k = 0; k < page->m_size; ++k)
                pool[p++] = std::move(page->m_data[k]);

            for (EntryIndex k = 0; k <= page->m_size; ++k)
                subs[s++] = std::exchange(page->m_children[k], nullptr);

            if (j + 1 < from)
                pool[p++] = std::move(this->m_data[first + j]);

            page->m_size = 0;
            delete page;
        }

        EntryCount keyTail   = this->m_size - (first + from - 1);
        PageCount childTail = this->m_size + 1 - (first + from);
        Node*    tailKeys = new Node[keyTail ? keyTail : 1];
        MySelf** tailKids = new MySelf*[childTail ? childTail : 1]();

        for (EntryIndex k = 0; k < keyTail; ++k)
            tailKeys[k] = std::move(this->m_data[first + from - 1 + k]);
        for (EntryIndex k = 0; k < childTail; ++k)
            tailKids[k] = std::exchange(this->m_children[first + from + k], nullptr);

        for (EntryIndex k = 0; k < keyTail; ++k)
            this->m_data[first + to - 1 + k] = std::move(tailKeys[k]);
        for (EntryIndex k = 0; k < childTail; ++k)
            this->m_children[first + to + k] = tailKids[k];
        for (EntryIndex k = newSize + 1; k <= this->m_size; ++k)
            this->m_children[k] = nullptr;

        this->m_size = newSize;

        p = 0;
        s = 0;
        for (EntryIndex t = 0; t < to; ++t) {
            EntryCount sz   = inPages / to + (t < inPages % to ? 1 : 0);
            MySelf* page = new MySelf(order, leaf);

            for (EntryIndex k = 0; k < sz; ++k)
                page->m_data[k] = std::move(pool[p++]);
            for (EntryIndex k = 0; k <= sz; ++k)
                page->m_children[k] = subs[s++];

            page->m_size = sz;
            this->m_children[first + t] = page;

            if (t + 1 < to)
                this->m_data[first + t] = std::move(pool[p++]);
        }

        delete[] tailKeys;
        delete[] tailKids;
        delete[] pool;
        delete[] subs;
        return true;
    }
};

#endif // __BSTARPAGE_H__
