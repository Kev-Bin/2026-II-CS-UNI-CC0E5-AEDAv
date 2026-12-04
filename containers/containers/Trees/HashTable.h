#ifndef __HASH_TABLE_H__
#define __HASH_TABLE_H__

#include <initializer_list>
#include <utility>
#include "Binary Trees/AVLTree.h"


// Diccionario clave -> Ref (mapa ordenado: no calcula hash). Es un Container,
// pero no es un AVLTree: lo usa por composicion (m_tree) y solo expone la
// interfaz de mapa. Cada nodo guarda la clave en getValue() y su Ref en
// getRef().
template <typename K>
using HashTableNode = AVLTreeNode<K>;

template <typename K>
struct HashTableAscTraits  : AVLTreeAscTraits<K, HashTableNode<K>> {};

template <typename K>
struct HashTableDescTraits : AVLTreeDescTraits<K, HashTableNode<K>> {};

template <typename K, typename Traits = HashTableAscTraits<K>>
class HashTable :
    public Container<Traits, HashTable<K, Traits>>,
    public BackwardIterable<Traits> {

public:

    using Parent                = Container<Traits, HashTable<K, Traits>>;
    using Tree                  = AVLTree<Traits>;

    using value_type            = typename Parent::value_type;   // K
    using Node                  = typename Parent::Node;
    using key_type              = K;
    using mapped_type           = Ref;

    using ForwardIterator       = typename Parent::ForwardIterator;
    using ConstForwardIterator  = typename Parent::ConstForwardIterator;
    using BackwardIterator      = typename Traits::BackwardIterator;
    using ConstBackwardIterator = typename Traits::ConstBackwardIterator;

protected:

    using Parent::m_mutex;

    // m_tree tiene su propio mutex; aqui solo se toma el de la tabla, asi
    // que nunca se bloquea el mismo mutex dos veces.
    Tree m_tree;

    // Semantica de mapa: si la clave ya existe se actualiza su Ref en lugar
    // de insertar un duplicado.
    void internalPush(const value_type& key, Ref ref) override {
        if (Node* node = m_tree.find(key))
            node->setRef(ref);
        else
            m_tree.push(key, ref);
    }

    void internalRemove(const value_type& key, Ref ref) override { m_tree.remove(key, ref); }

    void internalClear() override { m_tree.clear(); }

    Parent& internalCopy(const HashTable& another) override {
        Parent::internalCopy(another);

        if (this != &another)
            m_tree = another.m_tree;

        return *this;
    }

public:

    HashTable() = default;

    HashTable(std::initializer_list<std::pair<value_type, Ref>> values) {
        for (const auto& [key, ref] : values)
            this->push(key, ref);
    }

    HashTable(const HashTable& another) : Parent() { this->copy(another); }

    HashTable(HashTable&& another) : Parent(), m_tree(std::move(another.m_tree)) {}

    HashTable& operator=(const HashTable& another) {
        this->copy(another);
        return *this;
    }

    ~HashTable() override = default;

    bool empty() const override { return m_tree.empty(); }

    ForwardIterator       begin() override          { return m_tree.begin(); }
    ForwardIterator       end() override            { return m_tree.end(); }
    ConstForwardIterator  cbegin() const override   { return m_tree.cbegin(); }
    ConstForwardIterator  cend() const override     { return m_tree.cend(); }

    BackwardIterator      rbegin() override         { return m_tree.rbegin(); }
    BackwardIterator      rend() override           { return m_tree.rend(); }
    ConstBackwardIterator crbegin() const override  { return m_tree.crbegin(); }
    ConstBackwardIterator crend() const override    { return m_tree.crend(); }

    // Claves en orden.
    auto inOrder()  { return m_tree.inOrder(); }
    auto rInOrder() { return m_tree.rInOrder(); }

    using Parent::remove;   // conserva remove(key, ref) de Container

    bool contains(const key_type& key) const {
        std::scoped_lock lock(m_mutex);
        return m_tree.find(key) != nullptr;
    }

    // Elimina la clave sin importar su Ref. Clave inexistente: no hace nada.
    void remove(const key_type& key) {
        std::scoped_lock lock(m_mutex);
        if (const Node* node = m_tree.find(key))
            m_tree.remove(key, node->getRef());
    }

    // Busqueda sin excepciones: puntero a la Ref asociada, o nullptr si la
    // clave no existe.
    mapped_type* find(const key_type& key) {
        std::scoped_lock lock(m_mutex);
        Node* node = m_tree.find(key);
        return node ? &node->getRef() : nullptr;
    }

    const mapped_type* find(const key_type& key) const {
        std::scoped_lock lock(m_mutex);
        const Node* node = m_tree.find(key);
        return node ? &node->getRef() : nullptr;
    }

    // Como std::map: si la clave no existe se inserta con Ref por defecto.
    mapped_type& operator[](const key_type& key) {
        std::scoped_lock lock(m_mutex);
        Node* node = m_tree.find(key);
        if (!node) {
            m_tree.push(key, mapped_type{});
            node = m_tree.find(key);
        }
        return node->getRef();
    }

    friend std::ostream& operator<<(std::ostream& os, const HashTable& table) {
        std::scoped_lock lock(table.m_mutex);
        return os << table.m_tree;
    }
};

#endif // __HASH_TABLE_H__
