/**
 * @file NodeIO.h
 * @brief Lectura y escritura de un GeneralNode en formato <tt>(valor,ref)</tt>.
 */
#ifndef __NODEIO_H__
#define __NODEIO_H__

#include "../../types.h"
#include "../GeneralNode.h"

/**
 * @brief Escribe el nodo como <tt>(valor,ref)</tt>.
 * @tparam T         Tipo del valor.
 * @tparam Reference Tipo de la referencia.
 * @param os   Flujo de salida.
 * @param node Nodo a escribir.
 * @return El mismo flujo.
 */
template <typename T, typename Reference>
std::ostream& operator << (std::ostream &os, const GeneralNode<T, Reference> &node) {

    os  << "("
        << node.getValue()
        << ","
        << node.getRef()
        << ")";

    return os;
}

/**
 * @brief Lee un nodo en formato <tt>(valor,ref)</tt>, ignorando espacios.
 *
 * Si el formato no coincide, marca @c failbit y deja el nodo sin cambios.
 *
 * @tparam T         Tipo del valor.
 * @tparam Reference Tipo de la referencia.
 * @param is   Flujo de entrada.
 * @param node Nodo destino.
 * @return El mismo flujo.
 */
template <typename T, typename Reference>
std::istream& operator >> (std::istream &is, GeneralNode<T, Reference> &node){
    Reference ref;

    typename GeneralNode<T, Reference>::Delim       d;
    typename GeneralNode<T, Reference>::value_type  value;


    if (!(is >> std::ws >> d) || d != '(') {
        is.setstate(std::ios::failbit);
        return is;
    }

    if (!(is >> std::ws >> value >> std::ws >> d) || d != ',') {
        is.setstate(std::ios::failbit);
        return is;
    }

    if (!(is >> std::ws >> ref >> std::ws >> d) || d != ')') {
        is.setstate(std::ios::failbit);
        return is;
    }

    node.setValue(value);
    node.setRef(ref);

    return is;
}

#endif // __NODE_H__