#ifndef __BTREE_H__
#define __BTREE_H__

#include <initializer_list>
#include <ostream>
#include <string>
#include <utility>
#include "BTreePage.h"
#include "BTreeIterator.h"

// PageT es enchufable (como NodeT en BinaryTreeTraits): cualquier pagina con
// la interfaz de BTreePage (Node, isLeaf, size, child, operator[], ...).
template <typename CompareTraits, typename PageT = BTreePage<typename CompareTraits::value_type>>
struct BTreeTraits {

    using value_type            = typename CompareTraits::value_type;
    using Compare               = typename CompareTraits::Compare;
    using Page                  = PageT;
    using Node                  = typename Page::Node;

    using ForwardIterator       = BTreeIterator<Page>;
    using ConstForwardIterator  = BTreeIterator<Page, true>;
};

template <typename T, typename PageT = BTreePage<T>>
struct BTreeAscTraits  : BTreeTraits<AscendingTraits<T>, PageT> {};

template <typename T, typename PageT = BTreePage<T>>
struct BTreeDescTraits : BTreeTraits<DescendingTraits<T>, PageT> {};

template <typename Traits>
class BTree : public Container<Traits, BTree<Traits>> {

public:

    using Parent                = Container<Traits, BTree<Traits>>;

    using value_type            = typename Parent::value_type;
    using Node                  = typename Parent::Node;
    using Page                  = typename Traits::Page;
    using Compare               = typename Traits::Compare;
    using ForwardIterator       = typename Parent::ForwardIterator;
    using ConstForwardIterator  = typename Parent::ConstForwardIterator;

protected:

    using Parent::m_comp;
    using Parent::m_mutex;

    size_t m_order = 3;
    Page* m_pRoot = nullptr;

    void internalPush(const value_type& value, Ref ref) override {
        if (!m_pRoot)
            m_pRoot = new Page(m_order);

        internalPush(value, ref, m_pRoot);

        if (m_pRoot->isOverflow()) {
            Page* root = new Page(m_order, false);

            root->setChild(0, m_pRoot);
            root->split(0);
            m_pRoot = root;
        }
    }

    void internalPush(const value_type& value, Ref ref, Page* page) {
        size_t i = page->findPlace(value, m_comp);

        if (!page->isLeaf()) {
            Page* child = page->child(i);
            internalPush(value, ref, child);

            if (child->isOverflow())
                page->split(i);
            return;
        }

        page->insert(i, Node(value, ref));
    }

    void internalRemove(const value_type& value, Ref ref) override {
        if (!m_pRoot)
            return;

        internalRemove(value, ref, m_pRoot);

        if (m_pRoot->empty()) {
            Page* old = m_pRoot;
            m_pRoot = old->isLeaf() ? nullptr : old->child(0);
            old->setChild(0, nullptr);
            delete old;
        }
    }

    bool internalRemove(const value_type& value, Ref ref, Page* page) {
        size_t hi = page->findPlace(value, m_comp);
        size_t lo = hi;
        while (lo > 0 && !m_comp((*page)[lo - 1].getValue(), value))
            --lo;

        for (size_t j = lo; j <= hi; ++j) {

            if (!page->isLeaf() && internalRemove(value, ref, page->child(j))) {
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

    Node removeMax(Page* page) {
        if (page->isLeaf())
            return page->remove(page->size() - 1);

        size_t last = page->size();
        Node   max = removeMax(page->child(last));
        fixUnderflow(page, last);
        return max;
    }

    void fixUnderflow(Page* parent, size_t i) {
        if (!parent->child(i)->isUnderflow())
            return;

        if (parent->borrow(i, true) || parent->borrow(i, false))
            return;

        parent->merge(i > 0 ? i - 1 : i);
    }

    void internalClear() override {
        delete m_pRoot;
        m_pRoot = nullptr;
    }

    Parent& internalCopy(const BTree& another) override {
        Parent::internalCopy(another);

        if (this != &another) {
            m_order = another.m_order;
            m_pRoot = another.m_pRoot ? new Page(*another.m_pRoot) : nullptr;
        }

        return *this;
    }

    std::ostream& printTree(std::ostream& os) const {
        if (!empty())
            printPage(os, m_pRoot, "", true, true);

        return os;
    }

    void printPage(std::ostream& os, const Page* page, const std::string& prefix, bool isLast, bool isRoot) const {
        os << prefix << (isRoot ? "" : (isLast ? "└── " : "├── ")) << '[';

        for (size_t i = 0; i < page->size(); ++i)
            os << (i ? " | " : "") << (*page)[i];

        os << "]\n";

        if (page->isLeaf())
            return;

        std::string next = isRoot ? "" : prefix + (isLast ? "    " : "│   ");

        for (size_t i = 0; i <= page->size(); ++i)
            printPage(os, page->child(i), next, i == page->size(), false);
    }

public:

    BTree(size_t order = 3) : m_order(order < 3 ? 3 : order) {}

    BTree(const BTree& another) : Parent() { this->copy(another); }

    BTree(BTree&& another) : Parent() {
        std::scoped_lock lock(another.m_mutex);

        m_comp = std::move(another.m_comp);
        m_order = another.m_order;
        m_pRoot = std::exchange(another.m_pRoot, nullptr);
    }

    // El ctor de movimiento borra el operator= implicito, que ademas oculta
    // Container::operator=; hay que declararlo explicitamente.
    BTree& operator=(const BTree& another) {
        this->copy(another);
        return *this;
    }

    BTree(std::initializer_list<std::pair<value_type, Ref>> values, size_t order = 3) : BTree(order) {
        for (const auto& [value, ref] : values)
            this->push(value, ref);
    }

    ~BTree() override { this->clear(); }

    size_t order() const { return m_order; }

    bool empty() const override { return !m_pRoot || m_pRoot->empty(); }

    ForwardIterator      begin() override           { return ForwardIterator(m_pRoot); }
    ForwardIterator      end() override             { return ForwardIterator(nullptr); }
    ConstForwardIterator cbegin() const override    { return ConstForwardIterator(m_pRoot); }
    ConstForwardIterator cend() const override      { return ConstForwardIterator(nullptr); }

    friend std::ostream& operator<<(std::ostream& os, const BTree<Traits>& tree) {
        std::scoped_lock lock(tree.m_mutex);
        return tree.printTree(os);
    }
};

#endif //__BTREE_H__
