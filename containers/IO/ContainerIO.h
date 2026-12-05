/**
 * @file ContainerIO.h
 * @brief Persistencia de contenedores: escritura y lectura en formato <tt>[(v,ref),(v,ref),...]</tt>.
 *
 * El formato guarda solo los pares, no la forma interna de la estructura:
 * al leer, la estructura se reconstruye insertando cada par.
 */
#ifndef __CONTAINERIO_H__
#define __CONTAINERIO_H__

#include "../Container.h"
#include <istream>
#include <ostream>
#include "NodeIO.h"

/**
 * @brief Escribe el contenedor como <tt>[(v,ref),(v,ref),...]</tt> tomando su mutex.
 *
 * Recorre con cApplyFunction, es decir, con el iterador de la estructura
 * (en BPlusTree, solo las hojas).
 *
 * @tparam Traits  Traits del contenedor.
 * @tparam Derived Clase concreta del contenedor.
 * @param os        Flujo de salida.
 * @param container Contenedor a escribir.
 * @return El mismo flujo.
 */
template <typename Traits, typename Derived>
std::ostream& operator<<(std::ostream& os, const Container<Traits, Derived>& container) {
    using Node = typename Container<Traits, Derived>::Node;

    std::scoped_lock lock(container.m_mutex);

    bool first = true;

    os << '[';
    container.cApplyFunction([&](const Node& node) {
        if (!first) os << ',';
        os << node;
        first = false;
    });

    return os << ']';
}

/**
 * @brief Reemplaza el contenido por los pares leídos de <tt>[(v,ref),...]</tt>, tomando el mutex.
 *
 * Si el flujo no empieza con @c '[' no modifica el contenedor. Si no, lo
 * vacía e inserta cada par con internalPush hasta encontrar @c ']'.
 *
 * @tparam Traits  Traits del contenedor.
 * @tparam Derived Clase concreta del contenedor.
 * @param is        Flujo de entrada.
 * @param container Contenedor destino.
 * @return El mismo flujo.
 */
template <typename Traits, typename Derived>
std::istream& operator>>(std::istream& is, Container<Traits, Derived>& container) {
    using Node  = typename Container<Traits, Derived>::Node;
    using Delim = typename Container<Traits, Derived>::Delim;

    Node node;
    Delim d;

    is >> std::ws >> d;
    if (d != '[') return is;
    std::scoped_lock lock(container.m_mutex);
    container.internalClear();
    is >> std::ws;
    if (is.peek() == ']') return is >> d;

    while (is >> node) {
        container.internalPush(node.getValue(), node.getRef());
        is >> std::ws >> d;
        if (d == ']') break;
    }

    return is;
}
#endif // __CONTAINERIO_H__