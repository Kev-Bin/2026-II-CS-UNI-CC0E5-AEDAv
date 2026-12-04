#ifndef __BTREEITERATOR_H__
#define __BTREEITERATOR_H__

#include <type_traits>
#include "../../../Iterator.h"
#include "../../vector.h"

template <typename Page, bool IsConst = false>
class BTreeIterator : public Iterator<typename Page::Node, IsConst> {

public:

    using MySelf        = BTreeIterator<Page, IsConst>;
    using Parent        = Iterator<typename Page::Node, IsConst>;
    using value_type    = typename Parent::value_type;
    using PagePtr       = std::conditional_t<IsConst, const Page*, Page*>;
    using Parent::set;

private:

    Vector<PagePtr> m_stack;
    PagePtr m_page  = nullptr;
    size_t m_index = 0;

public:

    BTreeIterator(PagePtr root) : Parent(nullptr) { if (root) descendFirst(root); }

    MySelf& operator++() override {
        if (!this->m_ptr) return *this;

        if (!m_page->isLeaf()) {
            size_t next = m_index + 1;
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
