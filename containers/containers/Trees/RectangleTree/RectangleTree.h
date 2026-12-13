/**
 * @file RectangleTree.h
 * @brief R-tree bidimensional con inserción y división cuadrática.
 */
#pragma once

#include <memory>
#include <utility>
#include <vector>
#include "RectanglePage.h"
#include "RectangleTreeSnapshot.h"

/**
 * @brief Índice espacial de pares (rectángulo, referencia) en dos dimensiones.
 *
 * Las hojas guardan los registros y cada rama guarda la envolvente de su hijo.
 * La inserción elige la rama que menos amplía su envolvente y aplica una
 * división cuadrática al desbordar. El borrado condensa las ramas con baja
 * ocupación y reinserta sus registros restantes.
 *
 * @code{.cpp}
 * RectangleTree tree;
 * tree.push({0, 0, 2, 2}, 1);
 * std::vector<RectangleTree::Node> matches;
 * tree.search({2, 2, 3, 3}, matches); // Incluye el registro por el borde común.
 * @endcode
 *
 * @see @ref guia_rectangle_tree
 * @see Rectangle, RectanglePage, RectangleTreeSnapshot
 */
class RectangleTree {
public:
    using Node = RectanglePage::Node; ///< Registro con rectángulo y referencia.
    using SearchPath = std::vector<EntryIndex>; ///< Índices de hijo desde la raíz hasta una página.

    /**
     * @brief Crea un R-tree vacío.
     * @param capacity Máximo de entradas por página tras el rebalanceo. El mínimo admitido es 3.
     */
    RectangleTree(EntryCount capacity = 4) : m_capacity(capacity < 3 ? 3 : capacity) {}

    RectangleTree(const RectangleTree&) = delete;
    RectangleTree& operator=(const RectangleTree&) = delete;

    EntryCount capacity() const { return m_capacity; } ///< Capacidad configurada por página.
    RecordCount size() const { return m_size; } ///< Número de registros del árbol.
    bool empty() const { return m_size == 0; } ///< Indica si el árbol carece de registros.

    /// @brief Raíz prestada para inspección. Su vigencia puede terminar al modificar el árbol.
    const RectanglePage* root() const { return m_root.get(); }

    /// @brief Copia envolventes, referencias y conexiones por índice.
    /// @return Copia independiente de las páginas actuales.
    RectangleTreeSnapshot snapshot() const {
        RectangleTreeSnapshot result;
        if (m_root)
            result.root = capturePage(*m_root, 0, result);
        return result;
    }

    /// @brief Elimina todos los registros y libera sus páginas.
    void clear() {
        m_root.reset();
        m_size = 0;
    }

    /**
     * @brief Comprueba si ya existe el par exacto de rectángulo y referencia.
     * @param rect Rectángulo buscado.
     * @param ref Referencia buscada.
     * @return Verdadero si ambos identifican un registro presente.
     */
    bool contains(const Rectangle& rect, Ref ref) const {
        return m_root && rect.valid() && containsIn(*m_root, rect, ref);
    }

    /**
     * @brief Reemplaza results por los registros que intersectan la región.
     * @param region Rectángulo cerrado de consulta.
     * @param[out] results Registros coincidentes en orden de recorrido.
     * @param[out] visited Caminos a las páginas visitadas, si se solicita. La raíz tiene un camino vacío.
     * @return false si la región es inválida. Una consulta válida sin
     *         coincidencias devuelve true con results vacío.
     */
    bool search(const Rectangle& region, std::vector<Node>& results,
                std::vector<SearchPath>* visited = nullptr) const {
        const Rectangle query = region; // La región puede venir de un resultado anterior.
        results.clear();
        if (visited)
            visited->clear();
        if (!query.valid())
            return false;
        if (m_root) {
            SearchPath path;
            searchIn(*m_root, query, results, visited, path);
        }
        return true;
    }

    /**
     * @brief Inserta un par de rectángulo y referencia.
     * @param rect Rectángulo que se va a indexar.
     * @param ref Referencia asociada al rectángulo.
     * @return Falso si el rectángulo es inválido o el par ya existe.
     */
    bool push(const Rectangle& rect, Ref ref) {
        if (!rect.valid() || contains(rect, ref))
            return false;

        insert(rect, ref);
        ++m_size;
        return true;
    }

    /**
     * @brief Borra el par exacto y reinserta los registros de las ramas desprendidas.
     * @param rect Rectángulo del registro buscado.
     * @param ref Referencia del registro buscado.
     * @return Verdadero si se borró el registro.
     */
    bool remove(const Rectangle& rect, Ref ref) {
        if (!m_root || !rect.valid())
            return false;

        SearchPath path;
        if (!findPath(*m_root, rect, ref, path))
            return false;

        // El último índice corresponde al registro. Si una página pierde su
        // ocupación mínima, su padre también perderá una entrada.
        std::vector<RectanglePage*> pages{m_root.get()};
        for (Depth i = 0; i + 1 < path.size(); ++i)
            pages.push_back(pages.back()->childAt(path[i]));
        Depth keep = pages.size();
        while (keep > 1 && pages[keep - 1]->size() == pages[keep - 1]->minEntries())
            --keep;

        std::vector<Node> displaced;
        if (keep < pages.size())
            collectRecords(*pages[keep], *pages.back(), path.back(), displaced);

        if (displaced.empty()) {
            removeAt(path, keep);
        } else {
            // La reinserción puede reservar memoria. Trabajar en una copia
            // conserva los registros originales si alguna reserva falla.
            RectangleTree updated(m_capacity);
            updated.m_root = copyPage(*m_root);
            updated.removeAt(path, keep);
            for (const Node& node : displaced)
                updated.insert(node.getValue(), node.getRef());
            m_root = std::move(updated.m_root);
        }
        --m_size;
        return true;
    }

private:
    static PageIndex capturePage(const RectanglePage& page, Depth depth,
                                         RectangleTreeSnapshot& snapshot) {
        const PageIndex index = snapshot.pages.size();
        RectangleTreeSnapshot::Page copy{{}, depth, {}, {}};
        page.bounds(copy.bounds);
        snapshot.pages.emplace_back();
        for (EntryIndex i = 0; i < page.size(); ++i) {
            if (page.isLeaf()) {
                copy.entries.push_back({*page.boundsAt(i), page.recordAt(i)->getRef()});
            } else {
                copy.entries.push_back({*page.boundsAt(i), {}});
                copy.children.push_back(capturePage(*page.childAt(i), depth + 1, snapshot));
            }
        }
        snapshot.pages[index] = std::move(copy);
        return index;
    }

    void insert(const Rectangle& rect, Ref ref) {
        if (!m_root) {
            m_root = std::make_unique<RectanglePage>(m_capacity);
            m_root->appendRecord(rect, ref);
            return;
        }

        std::vector<PathEntry> path;
        RectanglePage* page = m_root.get();
        while (!page->isLeaf()) {
            const EntryIndex index = chooseChild(*page, rect);
            path.push_back({page, index, {}});
            page = page->childAt(index);
        }
        path.push_back({page, 0, {}});

        // Reserva antes de modificar el árbol. Solo pueden dividirse las
        // páginas llenas consecutivas desde la hoja hacia la raíz.
        std::vector<Group> groups;
        RectanglePage::Child newRoot;
        if (page->size() == m_capacity) {
            groups.resize(m_capacity + 1);
            for (Depth i = path.size(); i > 0; --i) {
                PathEntry& entry = path[i - 1];
                if (entry.page->size() < m_capacity)
                    break;
                entry.sibling = std::make_unique<RectanglePage>(m_capacity, entry.page->isLeaf());
            }
            if (path.front().sibling)
                newRoot = std::make_unique<RectanglePage>(m_capacity, false);
        }

        page->appendRecord(rect, ref);
        for (Depth i = path.size(); i > 0; --i) {
            PathEntry& entry = path[i - 1];
            if (entry.sibling)
                split(*entry.page, *entry.sibling, groups);

            if (i > 1) {
                PathEntry& parent = path[i - 2];
                parent.page->refreshBounds(parent.childIndex);
                if (entry.sibling)
                    parent.page->appendChild(entry.sibling);
            } else if (newRoot) {
                newRoot->appendChild(m_root);
                newRoot->appendChild(entry.sibling);
                m_root = std::move(newRoot);
            }
        }
    }

    void removeAt(const SearchPath& path, Depth keep) {
        removeFrom(*m_root, path, 0, keep);
        while (!m_root->isLeaf() && m_root->size() == 1)
            m_root = m_root->detachChild(0);
        if (m_root->empty())
            m_root.reset();
    }

    static void removeFrom(RectanglePage& page, const SearchPath& path,
                           Depth depth, Depth keep) {
        const EntryIndex index = path[depth];
        if (page.isLeaf()) {
            page.removeRecord(index);
        } else if (depth + 1 == keep) {
            page.detachChild(index);
        } else {
            removeFrom(*page.childAt(index), path, depth + 1, keep);
            page.refreshBounds(index);
        }
    }

    static bool findPath(const RectanglePage& page, const Rectangle& rect, Ref ref,
                         SearchPath& path) {
        for (EntryIndex i = 0; i < page.size(); ++i) {
            const Rectangle& bounds = *page.boundsAt(i);
            if (page.isLeaf()) {
                if (bounds == rect && page.recordAt(i)->getRef() == ref) {
                    path.push_back(i);
                    return true;
                }
            } else if (bounds.contains(rect)) {
                path.push_back(i);
                if (findPath(*page.childAt(i), rect, ref, path))
                    return true;
                path.pop_back();
            }
        }
        return false;
    }

    static void collectRecords(const RectanglePage& page, const RectanglePage& target,
                               EntryIndex recordIndex, std::vector<Node>& records) {
        for (EntryIndex i = 0; i < page.size(); ++i) {
            if (!page.isLeaf())
                collectRecords(*page.childAt(i), target, recordIndex, records);
            else if (&page != &target || i != recordIndex)
                records.push_back(*page.recordAt(i));
        }
    }

    static RectanglePage::Child copyPage(const RectanglePage& page) {
        auto copy = std::make_unique<RectanglePage>(page.capacity(), page.isLeaf());
        for (EntryIndex i = 0; i < page.size(); ++i) {
            if (page.isLeaf()) {
                const Node& node = *page.recordAt(i);
                copy->appendRecord(node.getValue(), node.getRef());
            } else {
                auto child = copyPage(*page.childAt(i));
                copy->appendChild(child);
            }
        }
        return copy;
    }

    enum class Group { unassigned, first, second };

    struct PathEntry {
        RectanglePage* page;
        EntryIndex childIndex;
        RectanglePage::Child sibling;
    };

    struct SplitGroup {
        Rectangle bounds;
        EntryCount size = 1;

        void add(const Rectangle& rect) {
            bounds = bounds.merged(rect);
            ++size;
        }
    };

    static bool containsIn(const RectanglePage& page, const Rectangle& rect, Ref ref) {
        for (EntryIndex i = 0; i < page.size(); ++i) {
            const Rectangle& bounds = *page.boundsAt(i);
            if (page.isLeaf()) {
                if (bounds == rect && page.recordAt(i)->getRef() == ref)
                    return true;
            } else if (bounds.contains(rect) && containsIn(*page.childAt(i), rect, ref)) {
                return true;
            }
        }
        return false;
    }

    static void searchIn(const RectanglePage& page, const Rectangle& region,
                         std::vector<Node>& results, std::vector<SearchPath>* visited,
                         SearchPath& path) {
        if (visited)
            visited->push_back(path);
        for (EntryIndex i = 0; i < page.size(); ++i) {
            if (!page.boundsAt(i)->intersects(region))
                continue;
            if (page.isLeaf()) {
                results.push_back(*page.recordAt(i));
            } else {
                if (visited)
                    path.push_back(i);
                searchIn(*page.childAt(i), region, results, visited, path);
                if (visited)
                    path.pop_back();
            }
        }
    }

    static WideReal area(const Rectangle& rect) {
        if (rect.xMin == rect.xMax || rect.yMin == rect.yMax)
            return 0;
        const WideReal xMax = rect.xMax;
        const WideReal yMax = rect.yMax;
        return (xMax - rect.xMin) * (yMax - rect.yMin);
    }

    // Evita restar dos infinitos si las coordenadas y el tipo intermedio tienen el mismo rango.
    static WideReal difference(WideReal left, WideReal right) {
        return left == right ? 0 : left - right;
    }

    static WideReal enlargement(const Rectangle& bounds, const Rectangle& rect) {
        return difference(area(bounds.merged(rect)), area(bounds));
    }

    static bool prefer(WideReal growth, WideReal surface, EntryCount count,
                       WideReal bestGrowth, WideReal bestSurface, EntryCount bestCount) {
        if (growth != bestGrowth)
            return growth < bestGrowth;
        if (surface != bestSurface)
            return surface < bestSurface;
        return count < bestCount;
    }

    static EntryIndex chooseChild(const RectanglePage& page, const Rectangle& rect) {
        EntryIndex best = 0;
        const Rectangle* bestBounds = page.boundsAt(best);
        for (EntryIndex i = 1; i < page.size(); ++i) {
            const Rectangle& bounds = *page.boundsAt(i);
            if (prefer(enlargement(bounds, rect), area(bounds), page.childAt(i)->size(),
                       enlargement(*bestBounds, rect), area(*bestBounds), page.childAt(best)->size())) {
                best = i;
                bestBounds = &bounds;
            }
        }
        return best;
    }

    static WideReal waste(const Rectangle& first, const Rectangle& second) {
        return difference(area(first.merged(second)), area(first) + area(second));
    }

    static void split(RectanglePage& page, RectanglePage& sibling, std::vector<Group>& groups) {
        const EntryCount count = page.size();
        EntryIndex seedA = 0;
        EntryIndex seedB = 1;
        WideReal bestWaste = waste(*page.boundsAt(seedA), *page.boundsAt(seedB));
        for (EntryIndex i = 0; i < count; ++i) {
            groups[i] = Group::unassigned;
            for (EntryIndex j = i + 1; j < count; ++j) {
                const WideReal candidate = waste(*page.boundsAt(i), *page.boundsAt(j));
                if (candidate > bestWaste) {
                    bestWaste = candidate;
                    seedA = i;
                    seedB = j;
                }
            }
        }

        groups[seedA] = Group::first;
        groups[seedB] = Group::second;
        SplitGroup first{*page.boundsAt(seedA)};
        SplitGroup second{*page.boundsAt(seedB)};
        for (EntryCount remaining = count - 2; remaining > 0; --remaining) {
            if (first.size + remaining == page.minEntries() ||
                second.size + remaining == page.minEntries()) {
                const Group required = first.size + remaining == page.minEntries()
                    ? Group::first : Group::second;
                for (Group& group : groups)
                    if (group == Group::unassigned)
                        group = required;
                break;
            }

            EntryIndex next = 0;
            WideReal growthA = 0;
            WideReal growthB = 0;
            WideReal bestDifference = -1;
            for (EntryIndex i = 0; i < count; ++i) {
                if (groups[i] != Group::unassigned)
                    continue;
                const Rectangle& bounds = *page.boundsAt(i);
                const WideReal a = enlargement(first.bounds, bounds);
                const WideReal b = enlargement(second.bounds, bounds);
                const WideReal delta = difference(a, b);
                const WideReal gap = delta < 0 ? -delta : delta;
                if (gap > bestDifference) {
                    bestDifference = gap;
                    next = i;
                    growthA = a;
                    growthB = b;
                }
            }

            const Rectangle& bounds = *page.boundsAt(next);
            // Si todos los criterios empatan, conserva la prioridad del primer grupo.
            if (prefer(growthB, area(second.bounds), second.size,
                       growthA, area(first.bounds), first.size)) {
                groups[next] = Group::second;
                second.add(bounds);
            } else {
                groups[next] = Group::first;
                first.add(bounds);
            }
        }

        // Al quitar de mayor a menor, el intercambio con la última entrada
        // solo mueve entradas del primer grupo que ya fueron examinadas.
        for (EntryIndex i = count; i > 0; --i) {
            const EntryIndex index = i - 1;
            if (groups[index] != Group::second)
                continue;
            if (page.isLeaf()) {
                const Node& node = *page.recordAt(index);
                sibling.appendRecord(node.getValue(), node.getRef());
                page.removeRecord(index);
            } else {
                auto child = page.detachChild(index);
                sibling.appendChild(child);
            }
        }
    }

    EntryCount m_capacity;
    RecordCount m_size = 0;
    RectanglePage::Child m_root;
};
