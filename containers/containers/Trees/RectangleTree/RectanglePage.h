/**
 * @file RectanglePage.h
 * @brief Página de registros o ramas de un R-tree.
 */
#pragma once

#include <memory>
#include <utility>
#include <vector>
#include "../../../GeneralNode.h"
#include "Rectangle.h"

/**
 * @brief Hoja con registros o página interna con una envolvente por hijo.
 *
 * Cada página admite una entrada adicional mientras el árbol resuelve
 * un desbordamiento. Las ramas son dueñas de sus hijos. El árbol actualiza
 * la envolvente de una rama al terminar de modificar su hijo.
 */
class RectanglePage {
public:
    using Node = GeneralNode<Rectangle>; ///< Par de rectángulo y referencia.
    using Child = std::unique_ptr<RectanglePage>; ///< Propiedad exclusiva de una página hija.

    /**
     * @brief Crea una página vacía con espacio para el desbordamiento temporal.
     * @param capacity Máximo de entradas tras la división. El mínimo admitido es 3.
     * @param leaf Selecciona una hoja si es verdadero y una página interna si es falso.
     */
    explicit RectanglePage(EntryCount capacity = 4, bool leaf = true)
        : m_capacity(capacity < 3 ? 3 : capacity), m_leaf(leaf) {
        if (m_leaf)
            reserveEntries(m_records);
        else
            reserveEntries(m_branches);
    }

    RectanglePage(const RectanglePage&) = delete;
    RectanglePage& operator=(const RectanglePage&) = delete;

    EntryCount capacity() const { return m_capacity; }
    /// @brief Ocupación mínima fuera de la raíz, igual a la mitad entera de la capacidad.
    EntryCount minEntries() const { return m_capacity / 2; }
    EntryCount size() const { return m_leaf ? m_records.size() : m_branches.size(); }
    bool empty() const { return size() == 0; }
    bool isLeaf() const { return m_leaf; }
    bool isOverflow() const { return size() > m_capacity; }

    /// @brief Devuelve el registro de una hoja o nullptr si el índice no corresponde.
    const Node* recordAt(EntryIndex index) const {
        return index < m_records.size() ? &m_records[index] : nullptr;
    }

    /// @brief Devuelve un hijo prestado o nullptr si el índice no corresponde.
    RectanglePage* childAt(EntryIndex index) {
        return index < m_branches.size() ? m_branches[index].child.get() : nullptr;
    }

    /// @brief Devuelve un hijo prestado de solo lectura o nullptr si el índice no corresponde.
    const RectanglePage* childAt(EntryIndex index) const {
        return index < m_branches.size() ? m_branches[index].child.get() : nullptr;
    }

    /// @brief Devuelve el rectángulo de un registro o la envolvente de una rama.
    const Rectangle* boundsAt(EntryIndex index) const {
        if (index >= size())
            return nullptr;
        return m_leaf ? &m_records[index].getValue() : &m_branches[index].bounds;
    }

    /// @brief Calcula la envolvente de la página. Si está vacía, conserva out.
    bool bounds(Rectangle& out) const {
        if (empty())
            return false;

        Rectangle result = *boundsAt(0);
        for (EntryIndex i = 1; i < size(); ++i)
            result = result.merged(*boundsAt(i));
        out = result;
        return true;
    }

    /// @brief Agrega un registro válido a una hoja, si queda espacio.
    bool appendRecord(const Rectangle& rect, Ref ref) {
        if (!m_leaf || isOverflow() || !rect.valid())
            return false;
        m_records.emplace_back(rect, ref);
        return true;
    }

    /// @brief Quita un registro. El último registro puede ocupar su lugar.
    bool removeRecord(EntryIndex index) {
        if (index >= m_records.size())
            return false;
        if (index + 1 != m_records.size())
            m_records[index] = m_records.back();
        m_records.pop_back();
        return true;
    }

    /// @brief Agrega un hijo no vacío. Transfiere su propiedad solo al tener éxito.
    bool appendChild(Child& child) {
        if (m_leaf || isOverflow() || !child || child->m_parent)
            return false;
        for (auto* page = this; page; page = page->m_parent)
            if (page == child.get())
                return false;

        Rectangle bounds;
        if (!child->bounds(bounds))
            return false;

        m_branches.push_back({bounds, std::move(child)});
        m_branches.back().child->m_parent = this;
        return true;
    }

    /// @brief Recalcula la envolvente de un hijo existente y no vacío.
    bool refreshBounds(EntryIndex index) {
        if (index >= m_branches.size())
            return false;
        Branch& branch = m_branches[index];
        return branch.child->bounds(branch.bounds);
    }

    /// @brief Cede la propiedad de un hijo. La última rama puede ocupar su lugar.
    Child detachChild(EntryIndex index) {
        if (index >= m_branches.size())
            return {};

        Child child = std::move(m_branches[index].child);
        child->m_parent = nullptr;
        if (index + 1 != m_branches.size())
            m_branches[index] = std::move(m_branches.back());
        m_branches.pop_back();
        return child;
    }

private:
    struct Branch {
        Rectangle bounds;
        Child child;
    };

    template <typename Entry>
    void reserveEntries(std::vector<Entry>& entries) {
        // Evita desbordar el contador de entradas con capacidades que el vector no puede alojar.
        const EntryCount slots = m_capacity < entries.max_size() ? m_capacity + 1 : m_capacity;
        entries.reserve(slots);
    }

    EntryCount m_capacity;
    bool m_leaf;
    RectanglePage* m_parent = nullptr; ///< Padre prestado, usado para impedir ciclos.
    std::vector<Node> m_records;
    std::vector<Branch> m_branches;
};
