/**
 * @file BTree.h
 * @brief Árbol B genérico con páginas enchufables, duplicados y borrado por (valor, Ref).
 *
 * Define los traits (BTreeTraits, BTreeAscTraits, BTreeDescTraits) y la clase
 * BTree. El tipo de página es un parámetro de los traits, lo que permite que
 * BStarTree y BPlusTree reutilicen este árbol cambiando solo la página y
 * algunos métodos.
 *
 * @code
 * BTree<BTreeAscTraits<TX>> arbol(5);   // orden 5: hasta 4 claves por página
 * arbol.push(10, 1);
 * arbol.push(10, 2);                     // duplicado con otra Ref
 * arbol.remove(10, 1);                   // borra solo el par (10, 1)
 * std::cout << arbol;                    // dibujo de las páginas
 * arbol.write(std::cout);                // [(10,2)]
 * @endcode
 */
#ifndef __BTREE_H__
#define __BTREE_H__

#include <initializer_list>
#include <ostream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include "BTreePage.h"
#include "BTreeIterator.h"
#include "BTreeSnapshot.h"
#include "BTreeRebalanceTrace.h"

/**
 * @brief Agrupa los tipos que usa BTree.
 *
 * El tipo de página es enchufable (como @c NodeT en BinaryTreeTraits):
 * sirve cualquier página con la interfaz de BTreePage (Node, isLeaf, size,
 * child, operator[], findPlace, insert, remove, split, merge, borrow).
 *
 * @tparam CompareTraits Traits que aportan value_type y Compare
 *         (AscendingTraits<T> o DescendingTraits<T>).
 * @tparam PageT         Tipo de página; por defecto BTreePage.
 */
template <typename CompareTraits, typename PageT = BTreePage<typename CompareTraits::value_type>>
struct BTreeTraits {

    using value_type            = typename CompareTraits::value_type;  ///< Tipo del valor almacenado.
    using Compare               = typename CompareTraits::Compare;     ///< Comparador que define el orden.
    using Page                  = PageT;                               ///< Tipo de página.
    using Node                  = typename Page::Node;                 ///< Clave guardada en las páginas.

    using ForwardIterator       = BTreeIterator<Page>;                 ///< Iterador mutable (en orden).
    using ConstForwardIterator  = BTreeIterator<Page, true>;           ///< Iterador de solo lectura.
};

/// @brief Traits para un BTree en orden ascendente.
/// @tparam T     Tipo del valor almacenado.
/// @tparam PageT Tipo de página.
template <typename T, typename PageT = BTreePage<T>>
struct BTreeAscTraits  : BTreeTraits<AscendingTraits<T>, PageT> {};

/// @brief Traits para un BTree en orden descendente.
/// @tparam T     Tipo del valor almacenado.
/// @tparam PageT Tipo de página.
template <typename T, typename PageT = BTreePage<T>>
struct BTreeDescTraits : BTreeTraits<DescendingTraits<T>, PageT> {};

/**
 * @brief Árbol B de orden @c m.
 *
 * @par Páginas y orden
 * En el árbol B clásico una página admite hasta @c m-1 claves. Las páginas
 * que no son la raíz conservan al menos ⌈m/2⌉ − 1 claves. Una página interna
 * con @c k claves tiene @c k+1 hijos ordenados por los intervalos que delimitan
 * sus claves. Las hojas están todas a la misma profundidad.
 *
 * @par Inserción y borrado
 * La inserción baja hasta una hoja con el comparador de @p Traits. Admite
 * valores repetidos, incluso con la misma referencia. Si una página rebasa
 * su capacidad, se divide, promueve la clave central y puede desbordar al
 * padre. La división de la raíz aumenta la altura.
 * El borrado busca una ocurrencia del par (valor, Ref) entre las claves
 * equivalentes y los hijos adyacentes. En una página interna sustituye la
 * clave por su predecesora. Una página bajo el mínimo toma prestada una clave
 * a través del padre o se fusiona con una hermana. Si la raíz pierde su última
 * clave, su único hijo pasa a ser raíz o el árbol queda vacío.
 *
 * @par Recorrido y concurrencia
 * Los iteradores visitan claves de hojas y páginas internas en el orden del
 * comparador. Usa @c BTreeDescTraits para recorrer en orden descendente.
 * Los iteradores y empty() requieren sincronización externa si otro hilo
 * modifica el árbol. Las mutaciones públicas, la copia y snapshot() toman
 * el mutex. snapshot() copia las páginas con sus enlaces por índice y puede
 * usarse para recorrer la estructura mientras el árbol original cambia.
 *
 * @par Trazas y variantes
 * pushTraced() y removeTraced() aplican una modificación y copian los estados
 * antes y después de cada reparación registrada. Cada estado copia el árbol
 * completo, por lo que conviene usar estas operaciones cuando se necesitan
 * los pasos del rebalanceo. BStarTree cambia cómo se reparten las claves y
 * BPlusTree guarda los registros en hojas enlazadas y usa separadores en
 * las páginas internas.
 *
 * @tparam Traits BTreeAscTraits<T>, BTreeDescTraits<T> u otro BTreeTraits.
 *
 * @see BTreePage, BTreeIterator, BTreeSnapshot, BTreeRebalanceTrace, BStarTree, BPlusTree
 */
template <typename Traits>
class BTree : public Container<Traits, BTree<Traits>> {

public:

    using Parent                = Container<Traits, BTree<Traits>>;        ///< Clase base.

    using value_type            = typename Parent::value_type;             ///< Tipo del valor almacenado.
    using Node                  = typename Parent::Node;                   ///< Clave guardada en las páginas.
    using Page                  = typename Traits::Page;                   ///< Tipo de página.
    using Compare               = typename Traits::Compare;                ///< Comparador que define el orden.
    using ForwardIterator       = typename Parent::ForwardIterator;        ///< Iterador mutable.
    using ConstForwardIterator  = typename Parent::ConstForwardIterator;   ///< Iterador de solo lectura.

protected:

    using Parent::m_comp;
    using Parent::m_mutex;

    Order m_order = 3;         ///< Orden @c m del árbol (mínimo 3).
    Page* m_pRoot = nullptr;    ///< Raíz; nullptr si el árbol está vacío.

    /**
     * @brief Inserta el par (value, ref); si la raíz desborda, el árbol crece un nivel.
     * @param value Valor a insertar.
     * @param ref   Referencia asociada.
     * @complexity O(m · log n)
     */
    void internalPush(const value_type& value, Ref ref) override {
        if (!m_pRoot)
            m_pRoot = new Page(m_order);

        internalPush(value, ref, m_pRoot);

        if (m_pRoot->isOverflow()) {
            traceRepair(BTreeRebalance::growRoot, nullptr, 0, 1, 2, [&] {
                Page* root = new Page(m_order, false);
                root->setChild(0, m_pRoot);
                root->split(0);
                m_pRoot = root;
            });
        }
    }

    /**
     * @brief Baja recursivamente hasta la hoja e inserta; al volver parte los hijos desbordados.
     * @param value Valor a insertar.
     * @param ref   Referencia asociada.
     * @param page  Página actual del descenso.
     */
    void internalPush(const value_type& value, Ref ref, Page* page) {
        EntryIndex i = page->findPlace(value, m_comp);

        if (!page->isLeaf()) {
            Page* child = page->child(i);
            internalPush(value, ref, child);

            if (child->isOverflow())
                traceRepair(BTreeRebalance::split, page, i, 1, 2, [&] { page->split(i); });
            return;
        }

        page->insert(i, Node(value, ref));
    }

    /**
     * @brief Borra el par (value, ref); si la raíz queda vacía, el árbol baja un nivel.
     *
     * Si el par no existe no hace nada. La búsqueda y el borrado los hace
     * removeFrom() (virtual); este método solo agrega el ajuste de la raíz,
     * que es igual en todos los árboles.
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
            const bool leaf = old->isLeaf();
            traceRepair(leaf ? BTreeRebalance::emptyRoot : BTreeRebalance::shrinkRoot,
                        nullptr, 0, leaf ? 0 : 1, 0, [&] {
                m_pRoot = leaf ? nullptr : old->child(0);
                old->setChild(0, nullptr);
                delete old;
            });
        }
    }

    /**
     * @brief Busca y borra el par en el subárbol de @p page.
     *
     * Los iguales a @p value pueden estar en cualquiera de las claves e hijos
     * del rango [lo, hi]: @c lo es la primera clave no menor que @p value y
     * @c hi la primera mayor. Se revisan todos hasta encontrar la Ref.
     *
     * Si el par está en una página interna se reemplaza por su predecesor
     * (removeMax). Es virtual porque BPlusTree borra solo en hojas: en sus
     * páginas internas hay copias de enrutamiento que no se deben borrar.
     *
     * @param value Valor a borrar.
     * @param ref   Referencia del par a borrar.
     * @param page  Raíz del subárbol.
     * @return true si se borró el par.
     */
    virtual bool removeFrom(const value_type& value, Ref ref, Page* page) {
        EntryIndex hi = page->findPlace(value, m_comp);
        EntryIndex lo = hi;
        while (lo > 0 && !m_comp((*page)[lo - 1].getValue(), value))
            --lo;

        for (EntryIndex j = lo; j <= hi; ++j) {

            if (!page->isLeaf() && removeFrom(value, ref, page->child(j))) {
                fixUnderflow(page, j);
                return true;
            }

            if (j == hi || (*page)[j].getRef() != ref)
                continue;

            if (page->isLeaf()) {
                page->remove(j);
                return true;
            }

            (*page)[j] = removeMax(page->child(j));
            fixUnderflow(page, j);
            return true;
        }

        return false;
    }

    /**
     * @brief Quita y devuelve la mayor clave del subárbol (el predecesor).
     * @param page Raíz del subárbol (no vacío).
     * @return La clave quitada.
     */
    Node removeMax(Page* page) {
        if (page->isLeaf())
            return page->remove(page->size() - 1);

        EntryIndex last = page->size();
        Node   max = removeMax(page->child(last));
        fixUnderflow(page, last);
        return max;
    }

    /**
     * @brief Repara el hijo @p i de @p parent si quedó bajo el mínimo.
     *
     * Intenta un préstamo del hermano izquierdo, luego del derecho y, si
     * ninguno puede prestar, fusiona con un hermano. Es virtual para que
     * BStarTree aplique sus propias reglas (mínimo 2/3, fusión 3 → 2).
     *
     * @param parent Página padre.
     * @param i      Índice del hijo a reparar.
     */
    virtual void fixUnderflow(Page* parent, EntryIndex i) {
        if (!parent->child(i)->isUnderflow())
            return;

        if ((i > 0 && traceRepair(BTreeRebalance::borrow, parent, i - 1, 2, 2,
                                  [&] { return parent->borrow(i, true); })) ||
            (i < parent->size() && traceRepair(BTreeRebalance::borrow, parent, i, 2, 2,
                                              [&] { return parent->borrow(i, false); })))
            return;

        const EntryIndex first = i > 0 ? i - 1 : i;
        traceRepair(BTreeRebalance::merge, parent, first, 2, 1, [&] { parent->merge(first); });
    }

    /**
     * @brief Ejecuta una reparación y captura sus estados si hay una traza activa.
     * @tparam Repair Invocable sin argumentos que devuelve @c void o @c bool.
     * @param event Tipo de reparación.
     * @param parent Página que contiene a los hijos afectados, o @c nullptr para enfocar la raíz.
     * @param first Índice del primer hijo afectado.
     * @param from Número de hijos de origen indicados por la reparación.
     * @param to Número de hijos de destino indicados por la reparación.
     * @param repair Operación que modifica el árbol. Un retorno @c false descarta el estado previo.
     * @return Resultado de la reparación, o @c true si su retorno es @c void.
     */
    template <typename Repair>
    bool traceRepair(BTreeRebalance event, const Page* parent, EntryIndex first, PageCount from,
                     PageCount to, Repair repair) {
        auto apply = [&] {
            if constexpr (std::is_void_v<decltype(repair())>) {
                repair();
                return true;
            } else {
                return repair();
            }
        };
        if (!m_trace || !m_trace->complete)
            return apply();
        auto before = captureRepair(event, parent, first, from, to, true);
        if (!apply())
            return false;
        if (before && m_trace->complete) {
            saveRepair(std::move(before));
            saveRepair(captureRepair(event, parent, first, from, to, false));
        }
        return true;
    }

    /// @brief Libera todas las páginas.
    void internalClear() override {
        delete m_pRoot;
        m_pRoot = nullptr;
    }

    /**
     * @brief Copia profunda de @p another (orden, comparador y páginas).
     * @param another Árbol de origen.
     * @return Referencia a este árbol como Container.
     */
    Parent& internalCopy(const BTree& another) override {
        Parent::internalCopy(another);

        if (this != &another) {
            m_order = another.m_order;
            m_pRoot = another.m_pRoot ? new Page(*another.m_pRoot) : nullptr;
        }

        return *this;
    }

    /**
     * @brief Dibuja el árbol, una página por línea, con ramas tipo @c tree.
     * @param os Flujo de salida.
     * @return El mismo flujo.
     */
    std::ostream& printTree(std::ostream& os) const {
        if (!empty())
            printPage(os, m_pRoot, "", true, true);

        return os;
    }

    /**
     * @brief Dibuja una página y, recursivamente, sus hijos.
     * @param os     Flujo de salida.
     * @param page   Página a dibujar.
     * @param prefix Sangría acumulada de los niveles superiores.
     * @param isLast true si es el último hijo de su padre.
     * @param isRoot true si es la raíz (sin rama ni sangría).
     */
    void printPage(std::ostream& os, const Page* page, const std::string& prefix, bool isLast, bool isRoot) const {
        os << prefix << (isRoot ? "" : (isLast ? "└── " : "├── ")) << '[';

        for (EntryIndex i = 0; i < page->size(); ++i)
            os << (i ? " | " : "") << (*page)[i];

        os << "]\n";

        if (page->isLeaf())
            return;

        std::string next = isRoot ? "" : prefix + (isLast ? "    " : "│   ");

        for (EntryIndex i = 0; i <= page->size(); ++i)
            printPage(os, page->child(i), next, i == page->size(), false);
    }

public:

    /**
     * @brief Crea un árbol vacío.
     * @param order Orden @c m; valores menores a 3 se ajustan a 3.
     */
    BTree(Order order = 3) : m_order(order < 3 ? 3 : order) {}

    /// @brief Copia profunda. @param another Árbol a copiar.
    BTree(const BTree& another) : Parent() { this->copy(another); }

    /// @brief Toma las páginas de @p another, que queda vacío. @param another Árbol de origen.
    BTree(BTree&& another) : Parent() {
        std::scoped_lock lock(another.m_mutex);

        m_comp = std::move(another.m_comp);
        m_order = another.m_order;
        m_pRoot = std::exchange(another.m_pRoot, nullptr);
    }

    /**
     * @brief Asignación por copia profunda.
     *
     * El constructor de movimiento borra el operator= implícito, que además
     * oculta Container::operator=; por eso se declara explícitamente.
     *
     * @param another Árbol a copiar.
     * @return Referencia a este árbol.
     */
    BTree& operator=(const BTree& another) {
        this->copy(another);
        return *this;
    }

    /**
     * @brief Crea un árbol e inserta los pares dados, en ese orden.
     * @param values Pares (valor, Ref).
     * @param order  Orden @c m del árbol.
     */
    BTree(std::initializer_list<std::pair<value_type, Ref>> values, Order order = 3) : BTree(order) {
        for (const auto& [value, ref] : values)
            this->push(value, ref);
    }

    /// @brief Libera todas las páginas.
    ~BTree() override { this->clear(); }

    /// @brief Orden @c m del árbol. @return El orden.
    Order order() const { return m_order; }

    /**
     * @brief Copia las páginas y sus enlaces bajo el mutex del árbol.
     * @return Copia independiente con la raíz y los enlaces expresados como índices de página.
     */
    BTreeSnapshot<value_type, Ref> snapshot() const {
        std::scoped_lock lock(m_mutex);
        return snapshotUnlocked();
    }

    using RebalanceTrace = BTreeRebalanceTrace<value_type, Ref>; ///< Traza de una modificación.

    /**
     * @brief Inserta y captura el rebalanceo bajo el mismo mutex.
     * @param value Valor de la clave.
     * @param ref Referencia asociada.
     * @return Traza de las reparaciones. Puede estar vacía si no hubo cambios estructurales.
     * @see BTreeRebalanceTrace
     */
    RebalanceTrace pushTraced(const value_type& value, Ref ref) {
        return mutateTraced(value, ref, true);
    }

    /**
     * @brief Borra el par exacto y captura el rebalanceo bajo el mismo mutex.
     * @param value Valor de la clave que se busca.
     * @param ref Referencia del par que se busca.
     * @return Traza de las reparaciones. Un par ausente deja el árbol intacto y la traza vacía.
     * @see BTreeRebalanceTrace
     */
    RebalanceTrace removeTraced(const value_type& value, Ref ref) {
        return mutateTraced(value, ref, false);
    }

private:
    using RepairFrame = typename RebalanceTrace::Frame; ///< Estado de una reparación.
    RebalanceTrace* m_trace = nullptr; ///< Traza de la operación activa, protegida por el mutex.

    /**
     * @brief Aplica una modificación con una traza asociada durante toda la operación.
     * @param value Valor del registro.
     * @param ref Referencia del registro.
     * @param insert Verdadero para insertar y falso para borrar.
     * @return Secuencia de estados capturados y su indicador de completitud.
     */
    RebalanceTrace mutateTraced(const value_type& value, Ref ref, bool insert) {
        std::scoped_lock lock(m_mutex);
        RebalanceTrace trace;
        m_trace = &trace;
        try {
            if (insert && !m_pRoot) {
                traceRepair(BTreeRebalance::createRoot, nullptr, 0, 0, 0,
                            [&] { internalPush(value, ref); });
            } else if (insert) {
                internalPush(value, ref);
            } else {
                internalRemove(value, ref);
            }
        } catch (...) {
            m_trace = nullptr;
            throw;
        }
        m_trace = nullptr;
        return trace;
    }

    void failTrace() noexcept {
        m_trace->frames.clear();
        m_trace->complete = false;
    }

    void saveRepair(std::optional<RepairFrame> frame) noexcept {
        if (!frame || !m_trace->complete)
            return;
        try {
            m_trace->frames.push_back(std::move(*frame));
        } catch (...) {
            failTrace();
        }
    }

    std::optional<RepairFrame> captureRepair(BTreeRebalance event, const Page* parent,
                                             EntryIndex first, PageCount from, PageCount to,
                                             bool before) noexcept {
        if (!m_trace->complete)
            return {};
        try {
            std::vector<PageIndex> affected;
            // Antes de crecer, la raíz antigua aún no es hija de otra página.
            const PageCount children = before && event == BTreeRebalance::growRoot
                ? 0 : (before ? from : to);
            auto snapshot = snapshotUnlocked(parent ? parent : m_pRoot, &affected, first, children);
            return RepairFrame{event, before, from, to, std::move(snapshot), std::move(affected)};
        } catch (...) {
            failTrace();
            return {};
        }
    }

    /**
     * @brief Copia el árbol cuando el llamador ya tiene el mutex.
     * @param focus Página que se identifica en la copia, si se solicita.
     * @param[out] affected Si se proporciona, recibe los índices de @p focus y sus hijos afectados.
     * @param first Primer hijo afectado de @p focus.
     * @param count Cantidad de hijos afectados.
     * @return Copia en preorden con los enlaces entre hojas, si el tipo de página los admite.
     */
    BTreeSnapshot<value_type, Ref> snapshotUnlocked(const Page* focus = nullptr,
                                                    std::vector<PageIndex>* affected = nullptr,
                                                    EntryIndex first = 0, PageCount count = 0) const {
        BTreeSnapshot<value_type, Ref> result{m_order, std::nullopt, {}};
        if (!m_pRoot)
            return result;

        constexpr bool linkedLeaves = requires(const Page& page) { page.next(); };
        std::unordered_map<const Page*, PageIndex> leafIndices;
        auto copyPage = [&](auto& self, const Page* page) -> PageIndex {
            const PageIndex index = result.pages.size();
            result.pages.emplace_back();
            if (page == focus && affected)
                affected->push_back(index);
            for (EntryIndex i = 0; i < page->size(); ++i) {
                const auto& entry = (*page)[i];
                result.pages[index].entries.emplace_back(entry.getValue(), entry.getRef());
            }
            if (!page->isLeaf()) {
                for (EntryIndex i = 0; i <= page->size(); ++i) {
                    const PageIndex child = self(self, page->child(i));
                    result.pages[index].children.push_back(child);
                    if (page == focus && affected && i >= first && i - first < count)
                        affected->push_back(child);
                }
            }
            if constexpr (linkedLeaves) {
                if (page->isLeaf())
                    leafIndices.emplace(page, index);
            }
            return index;
        };
        result.root = copyPage(copyPage, m_pRoot);
        if constexpr (linkedLeaves) {
            for (const auto& [leaf, index] : leafIndices) {
                const auto next = leafIndices.find(leaf->next());
                if (next != leafIndices.end())
                    result.pages[index].nextLeaf = next->second;
            }
        }
        return result;
    }

public:
    /// @brief Indica si el árbol no tiene claves. @return true si está vacío.
    bool empty() const override { return !m_pRoot || m_pRoot->empty(); }

    /// @brief Iterador a la primera clave en orden. @return El iterador.
    ForwardIterator      begin() override           { return ForwardIterator(m_pRoot); }
    /// @brief Iterador de fin. @return El iterador.
    ForwardIterator      end() override             { return ForwardIterator(nullptr); }
    /// @brief Iterador constante a la primera clave en orden. @return El iterador.
    ConstForwardIterator cbegin() const override    { return ConstForwardIterator(m_pRoot); }
    /// @brief Iterador constante de fin. @return El iterador.
    ConstForwardIterator cend() const override      { return ConstForwardIterator(nullptr); }

    /**
     * @brief Dibuja el árbol (páginas y ramas) tomando el mutex.
     *
     * Para la lista plana de claves (formato de archivo) usar write().
     *
     * @param os   Flujo de salida.
     * @param tree Árbol a dibujar.
     * @return El mismo flujo.
     */
    friend std::ostream& operator<<(std::ostream& os, const BTree<Traits>& tree) {
        std::scoped_lock lock(tree.m_mutex);
        return tree.printTree(os);
    }
};

#endif //__BTREE_H__
