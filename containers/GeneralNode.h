/**
 * @file GeneralNode.h
 * @brief Par (valor, referencia): el elemento que guardan todos los contenedores.
 */
#ifndef __GENERALNODE_H__
#define __GENERALNODE_H__
#include <iostream>
#include "../types.h" // Ref

template <typename T, typename Reference>
class GeneralNode;

template <typename T, typename Reference>
std::ostream& operator<<(std::ostream&, const GeneralNode<T, Reference>&);

template <typename T, typename Reference>
std::istream& operator>>(std::istream&, GeneralNode<T, Reference>&);

/**
 * @brief Elemento básico: un valor y una referencia asociada.
 *
 * El valor es lo que se ordena; la referencia (por defecto Ref = long long)
 * identifica el elemento, por ejemplo la fila de un registro. Dos nodos con
 * el mismo valor y distinta referencia son elementos distintos, por eso los
 * contenedores borran por par (valor, Ref).
 *
 * Se lee y escribe con el formato <tt>(valor,ref)</tt> (ver NodeIO.h).
 *
 * @tparam T         Tipo del valor.
 * @tparam Reference Tipo de la referencia.
 */
template <typename T, typename Reference = Ref>
class GeneralNode{

public:

    using value_type    = T;                          ///< Tipo del valor.
    using Ref           = Reference;                  ///< Tipo de la referencia.
    using Delim         = std::istream::char_type;    ///< Tipo de los delimitadores de E/S.

private:

    value_type  m_value;    ///< Valor (clave de ordenamiento).
    Reference   m_ref;      ///< Referencia asociada.

public:

    /// @brief Nodo con valor y referencia por defecto (requerido por los arreglos: new Node[n]).
    GeneralNode()   = default; // requerido por resize(): new Node[new_cap]
    /**
     * @brief Crea un nodo con valor y referencia.
     * @param value Valor.
     * @param ref   Referencia asociada.
     */
    GeneralNode(const T& value, Reference ref) : m_value(value), m_ref(ref) {}
    /// @brief Copia valor y referencia. @param another Nodo a copiar.
    GeneralNode(const GeneralNode& another) : m_value(another.m_value), m_ref(another.m_ref) {}
    /// @brief Mueve valor y referencia. @param another Nodo de origen.
    GeneralNode(GeneralNode&& another) = default;
    /// @brief Destructor.
    ~GeneralNode()  = default;

    /// @brief Asignación por copia. @param another Nodo a copiar. @return Este nodo.
    GeneralNode& operator=(const GeneralNode& another) = default;
    /// @brief Asignación por movimiento. @param another Nodo de origen. @return Este nodo.
    GeneralNode& operator=(GeneralNode&& another)      = default;

    /// @brief Valor del nodo. @return Referencia al valor.
    value_type&         getValue()          { return m_value; }
    /// @copydoc getValue()
    const value_type&   getValue() const    { return m_value; }

    /// @brief Referencia asociada. @return Referencia a la Ref.
    Ref&                getRef()            { return m_ref; }
    /// @copydoc getRef()
    const Ref&          getRef()   const    { return m_ref; }

    /// @brief Cambia el valor. @param value Nuevo valor.
    void                setValue(const value_type& value)   { m_value = value; }
    /// @brief Cambia la referencia. @param ref Nueva referencia.
    void                setRef(Ref ref)                     { m_ref = ref; }

    /// @brief Escritura en formato <tt>(valor,ref)</tt> (definida en NodeIO.h).
    friend std::ostream& operator<< <T, Reference> (std::ostream &, const GeneralNode&);
    /// @brief Lectura en formato <tt>(valor,ref)</tt> (definida en NodeIO.h).
    friend std::istream& operator>> <T, Reference> (std::istream &, GeneralNode&);
};

#endif // __GENERALNODE_H__