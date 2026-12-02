#ifndef __BTREEPAGE_H__
#define __BTREEPAGE_H__

#include <cstddef>
#include <type_traits>
#include <utility>
#include "../../../Container.h"
#include "../../../GeneralNode.h"
#include "../../vector.h"
#include "../../../../types.h"

template <typename T, typename R = Ref>
class BTreePage {

public:

    using value_type    = T;
    using Node          = GeneralNode<T, R>;
    using MySelf        = BTreePage<T, R>;

private:

    size_t m_order      = 0;
    size_t m_size       = 0;
    bool m_leaf         = true;
    Node* m_data        = nullptr;
    MySelf** m_children = nullptr;

public:

    BTreePage(size_t order, bool leaf = true) : m_order(order < 3 ? 3 : order), m_leaf(leaf) {
        m_data = new Node[m_order];
        m_children  = new MySelf*[m_order + 1]();
    }

    BTreePage(const BTreePage& another) : m_order(another.m_order), m_size(another.m_size), m_leaf(another.m_leaf) {
        m_data = new Node[m_order];
        m_children  = new MySelf*[m_order + 1]();

        for (size_t i = 0; i < m_size; ++i)
            m_data[i] = another.m_data[i];

        if (!m_leaf)
            for (size_t i = 0; i <= m_size; ++i)
                if (another.m_children[i])
                    m_children[i] = new MySelf(*another.m_children[i]);
    }

    BTreePage(BTreePage&& another) : m_order(another.m_order), m_size(another.m_size), m_leaf(another.m_leaf), m_data(another.m_data), m_children(another.m_children) {
        another.m_size = 0;
        another.m_data = nullptr;
        another.m_children  = nullptr;
    }

    BTreePage& operator=(BTreePage another) {
        std::swap(m_order, another.m_order);
        std::swap(m_size,another.m_size);
        std::swap(m_leaf, another.m_leaf);
        std::swap(m_data, another.m_data);
        std::swap(m_children, another.m_children);
        return *this;
    }

    virtual ~BTreePage() {
        if (m_children)
            for (size_t i = 0; i <= m_size; ++i)
                delete m_children[i];

        delete[] m_children;
        delete[] m_data;
    }

    size_t order()      const { return m_order; }
    size_t size()       const { return m_size; }

    bool empty()        const { return m_size == 0; }
    bool isLeaf()       const { return m_leaf; }

    bool isOverflow()   const { return m_size > m_order - 1; }
    bool isUnderflow()  const { return m_size < (m_order + 1) / 2 - 1; }
    
    MySelf*         child(size_t i)         { return i <= m_size ? m_children[i] : nullptr; }
    const MySelf*   child(size_t i) const   { return i <= m_size ? m_children[i] : nullptr; }

    Node&       operator[](size_t i)        { return m_data[i]; }
    const Node& operator[](size_t i) const  { return m_data[i]; }

    void setChild(size_t i, MySelf* page) {
        if (i > m_size || m_leaf)
            return;

        m_children[i] = page;
    }

    template <typename Compare>
    size_t findPlace(const value_type& value, const Compare& comp) const {
        size_t l = 0, r = m_size;

        while (l < r) {
            size_t mid = l + (r - l) / 2;
            if (comp(value, m_data[mid].getValue()))
                r = mid;
            else
                l = mid + 1;
        }
        return l;
    }

    void insert(size_t i, const Node& node, MySelf* child = nullptr, bool left = false) {
        if (i > m_size || isOverflow() || (m_leaf && child)) 
            return;

        size_t c = left ? i : i + 1;

        for (size_t j = m_size; j > i; --j)
            m_data[j] = m_data[j - 1];
        
        for (size_t j = m_size + 1; j > c; --j)
            m_children[j] = m_children[j - 1];

        m_data[i] = node;
        m_children[c] = child;
        ++m_size;
    }

    Node remove(size_t i, bool left = false) {
        if (i >= m_size) 
            return Node();

        size_t c   = left ? i : i + 1;
        Node out = m_data[i];

        for (size_t j = i; j + 1 < m_size; ++j)
            m_data[j] = m_data[j + 1];
        for (size_t j = c; j < m_size; ++j)
            m_children[j] = m_children[j + 1];

        m_children[m_size] = nullptr;
        --m_size;
        return out;
    }

    void split(size_t i) {
        if (m_leaf || i > m_size || isOverflow() || !m_children[i] || !m_children[i]->isOverflow())
            return;

        MySelf* left = m_children[i];
        size_t  mid = m_order / 2;
        MySelf* right = new MySelf(m_order, left->m_leaf);

        right->m_size = left->m_size - mid - 1;
        for (size_t j = 0; j < right->m_size; ++j)
            right->m_data[j] = std::move(left->m_data[mid + 1 + j]);

        for (size_t j = 0; j <= right->m_size; ++j)
            right->m_children[j] = std::exchange(left->m_children[mid + 1 + j], nullptr);

        left->m_size = mid;
        insert(i, left->m_data[mid], right);
    }

    void merge(size_t i) {
        if (m_leaf || i >= m_size)
            return;

        MySelf& left  = *m_children[i];
        MySelf& right = *m_children[i + 1];
        
        if (left.m_size + 1 + right.m_size > m_order - 1)
            return;

        left.m_data[left.m_size] = remove(i);
        
        for (size_t j = 0; j < right.m_size; ++j)
            left.m_data[left.m_size + 1 + j] = std::move(right.m_data[j]);
        
        for (size_t j = 0; j <= right.m_size; ++j)
            left.m_children[left.m_size + 1 + j] = std::exchange(right.m_children[j], nullptr);

        left.m_size  += 1 + right.m_size;
        right.m_size  = 0;
        delete &right;
    }

    bool borrow(size_t i, bool left) {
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
            PagePtr     sub  = m_page->child(next);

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

        if (page->empty()) {
            m_page = nullptr;
            set(nullptr);
            return;
        }

        m_page  = page;
        m_index = 0;
        set(&(*page)[0]);
    }
};

template <typename CompareTraits, typename R = Ref>
struct BTreeTraits {

    using value_type            = typename CompareTraits::value_type;
    using Compare               = typename CompareTraits::Compare;
    using Page                  = BTreePage<value_type, R>;
    using Node                  = typename Page::Node;

    using ForwardIterator       = BTreeIterator<Page>;
    using ConstForwardIterator  = BTreeIterator<Page, true>;
};

template <typename T, typename R = Ref>
struct BTreeAscTraits  : BTreeTraits<AscendingTraits<T>, R> {};

template <typename T, typename R = Ref>
struct BTreeDescTraits : BTreeTraits<DescendingTraits<T>, R> {};

#endif // __BTREEPAGE_H__
