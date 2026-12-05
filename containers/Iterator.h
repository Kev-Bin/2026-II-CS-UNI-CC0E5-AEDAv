/**
 * @file Iterator.h
 * @brief Iterador base y mezclas de recorrido (ForwardIterable, BackwardIterable).
 */
#ifndef __ITERATOR_H__
#define __ITERATOR_H__

#include <iostream>
#include <stdexcept>
#include <algorithm>
#include "../foreach.h"

/**
 * @brief Iterador hacia adelante abstracto basado en un puntero al nodo actual.
 *
 * Cada estructura deriva su propio iterador e implementa operator++. Dos
 * iteradores son iguales si apuntan al mismo nodo; el fin del recorrido se
 * representa con el puntero que devuelve end() (normalmente nullptr o un
 * centinela).
 *
 * @tparam T       Tipo de nodo apuntado.
 * @tparam IsConst true para un iterador de solo lectura.
 */
template <typename T, bool IsConst = false>
class Iterator {

public:

    using iterator_category = std::forward_iterator_tag;                 ///< Categoría STL.
    using difference_type   = std::ptrdiff_t;                            ///< Tipo de distancia STL.
    using value_type        = std::conditional_t<IsConst, const T, T>;   ///< Nodo apuntado (const si @p IsConst).
    using pointer           = value_type*;                               ///< Puntero al nodo.
    using reference         = value_type&;                               ///< Referencia al nodo.

protected:

    pointer m_ptr = nullptr;   ///< Nodo actual.

public:

    /// @brief Crea un iterador apuntando a @p ptr. @param ptr Nodo inicial (o el de fin).
    Iterator(pointer ptr) : m_ptr(ptr) {}

    /// @brief Destructor virtual.
    virtual ~Iterator() = default;

    /**
     * @brief Cambia el nodo apuntado (lo usan los iteradores derivados).
     * @param ptr Nuevo nodo.
     * @return Referencia a este iterador.
     */
    Iterator& set(pointer ptr) {
        m_ptr = ptr;
        return *this;
    }

    /// @brief Avanza al siguiente nodo. @return Referencia a este iterador.
    virtual Iterator& operator++() = 0;

    /// @brief Nodo actual. @return Referencia al nodo.
    reference operator*() const { return *m_ptr; }
    /// @brief Acceso a miembros del nodo actual. @return Puntero al nodo.
    pointer operator->() const { return m_ptr; }

    /// @brief Igualdad por nodo apuntado. @param a Iterador. @param b Iterador. @return true si apuntan al mismo nodo.
    friend bool operator==(const Iterator& a, const Iterator& b) { return a.m_ptr == b.m_ptr; }
    /// @brief Desigualdad por nodo apuntado. @param a Iterador. @param b Iterador. @return true si apuntan a nodos distintos.
    friend bool operator!=(const Iterator& a, const Iterator& b) { return !(a == b); }
};

/**
 * @brief Mezcla que agrega recorridos hacia adelante a partir de begin()/end().
 *
 * La estructura implementa begin(), end(), cbegin() y cend(); a cambio
 * obtiene ApplyFunction, FirstThat y sus versiones const, construidas sobre
 * ::call / ::ccall de foreach.h. Ninguno de estos recorridos toma el mutex
 * del contenedor.
 *
 * @tparam Traits Traits con ForwardIterator, ConstForwardIterator y Node.
 */
template <typename Traits>
class ForwardIterable {

public:

    using ForwardIterator       = typename Traits::ForwardIterator;        ///< Iterador mutable.
    using ConstForwardIterator  = typename Traits::ConstForwardIterator;   ///< Iterador de solo lectura.
    using Node                  = typename Traits::Node;                   ///< Tipo de nodo.

protected:

    /// @brief Iterador al primer elemento. @return El iterador.
    virtual ForwardIterator         begin()         = 0;
    /// @brief Iterador de fin. @return El iterador.
    virtual ForwardIterator         end()           = 0;
    /// @brief Iterador constante al primer elemento. @return El iterador.
    virtual ConstForwardIterator    cbegin () const = 0;
    /// @brief Iterador constante de fin. @return El iterador.
    virtual ConstForwardIterator    cend () const   = 0;

public:

    /**
     * @brief Aplica @p func a cada nodo, en orden.
     * @tparam Func Invocable con (Node&, Args...).
     * @tparam Args Argumentos extra.
     * @param func Función a aplicar.
     * @param args Argumentos extra que recibe @p func.
     */
    template <typename Func, typename... Args>
    void ApplyFunction(Func func, Args... args) { call(func, std::forward<Args>(args)...); }

    /// @copydoc ApplyFunction
    template <typename Func, typename... Args>
    void cApplyFunction(Func func, Args... args) const { ccall(func, std::forward<Args>(args)...); }

    /**
     * @brief Primer nodo para el que @p func devuelve true.
     * @tparam Func Predicado invocable con (Node&, Args...).
     * @tparam Args Argumentos extra.
     * @param func Predicado.
     * @param args Argumentos extra que recibe @p func.
     * @return Referencia al nodo encontrado.
     * @throws std::runtime_error si ningún nodo cumple el predicado.
     */
    template <typename Func, typename... Args>
    Node& FirstThat(Func func, Args... args) { return call(func, std::forward<Args>(args)...); }

    /// @copydoc FirstThat
    template <typename Func, typename... Args>
    const Node& cFirstThat(Func func, Args... args) const { return ccall(func, std::forward<Args>(args)...); }

    /**
     * @brief Recorre con ::call: aplica @p func a todos o busca el primero que la cumpla.
     *
     * Si @p func devuelve void la aplica a todos; si devuelve un valor,
     * devuelve el primer nodo para el que es verdadero.
     *
     * @tparam Func Invocable con (Node&, Args...).
     * @tparam Args Argumentos extra.
     * @param func Función o predicado.
     * @param args Argumentos extra que recibe @p func.
     * @return Nada, o el nodo encontrado.
     * @throws std::runtime_error si @p func es un predicado y ningún nodo lo cumple.
     */
    template <typename Func, typename... Args>
    decltype(auto) call(Func func, Args&&... args) { return ::call(begin(), end(), std::forward<Func>(func), std::forward<Args>(args)...); }

    /// @copydoc call
    template <typename Func, typename... Args>
    decltype(auto) ccall(Func func, Args&&... args) const { return ::ccall(cbegin(), cend(), std::forward<Func>(func), std::forward<Args>(args)...); }
};

/**
 * @brief Mezcla que agrega recorridos hacia atrás a partir de rbegin()/rend().
 * @tparam Traits Traits con BackwardIterator, ConstBackwardIterator y Node.
 */
template <typename Traits>
class BackwardIterable {

public:

    using BackwardIterator      = typename Traits::BackwardIterator;        ///< Iterador inverso mutable.
    using ConstBackwardIterator = typename Traits::ConstBackwardIterator;   ///< Iterador inverso de solo lectura.
    using Node                  = typename Traits::Node;                    ///< Tipo de nodo.

    /// @brief Iterador al último elemento. @return El iterador.
    virtual BackwardIterator      rbegin()        = 0;
    /// @brief Iterador de fin del recorrido inverso. @return El iterador.
    virtual BackwardIterator      rend()          = 0;
    /// @brief Iterador constante al último elemento. @return El iterador.
    virtual ConstBackwardIterator crbegin() const = 0;
    /// @brief Iterador constante de fin del recorrido inverso. @return El iterador.
    virtual ConstBackwardIterator crend()   const = 0;

    /**
     * @brief Como ForwardIterable::call, pero de atrás hacia adelante.
     * @tparam Func Invocable con (Node&, Args...).
     * @tparam Args Argumentos extra.
     * @param func Función o predicado.
     * @param args Argumentos extra que recibe @p func.
     * @return Nada, o el nodo encontrado.
     */
    template <typename Func, typename... Args>
    decltype(auto) rcall(Func func, Args&&... args) {
        if constexpr (is_void_v<invoke_result_t<Func, Node&, Args...>>) {
            ::call(rbegin(), rend(), std::forward<Func>(func), std::forward<Args>(args)...);
        } else {
            return ::call(rbegin(), rend(), std::forward<Func>(func), std::forward<Args>(args)...);
        }
    }
};
#endif // _ITERATOR_H__