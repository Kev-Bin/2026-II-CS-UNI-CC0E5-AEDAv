/**
 * @file Container.h
 * @brief Clase base de todos los contenedores: interfaz común, mutex y traits de comparación.
 *
 * Define CompareTraits, AscendingTraits, DescendingTraits y Container. Las
 * estructuras concretas (listas, árboles, BTree, etc.) derivan de Container
 * e implementan los métodos @c internal*. Container aporta las versiones
 * públicas, que toman el mutex antes de delegar en ellos.
 */
#ifndef __CONTAINER_H__
#define __CONTAINER_H__

#include <utility>
#include <mutex>
#include "Iterator.h"
#include "../foreach.h"
#include "../types.h"

/**
 * @brief Par tipo de valor + comparador que define el orden de un contenedor.
 * @tparam T        Tipo del valor almacenado.
 * @tparam CompareT Comparador estricto (p. ej. std::less<T>).
 */
template <typename T, typename CompareT>
struct CompareTraits {
    using value_type = T;          ///< Tipo del valor almacenado.
    using Compare    = CompareT;   ///< Comparador que define el orden.
};

/// @brief Orden ascendente (std::less). @tparam T Tipo del valor almacenado.
template <typename T>
struct AscendingTraits : public CompareTraits<T, std::less<T>> {};

/// @brief Orden descendente (std::greater). @tparam T Tipo del valor almacenado.
template <typename T>
struct DescendingTraits : public CompareTraits<T, std::greater<T>> {};

template <typename Traits, typename Derived>
class Container;

template <typename Traits, typename Derived>
std::ostream& operator<<(std::ostream&, const Container<Traits, Derived>&);

template <typename Traits, typename Derived>
std::istream& operator>>(std::istream&, Container<Traits, Derived>&);

/**
 * @brief Base abstracta de los contenedores de pares (valor, Ref).
 *
 * - **Patrón internal\***: push(), remove(), clear() y copy() toman
 *   @c m_mutex y delegan en internalPush(), internalRemove(), internalClear()
 *   e internalCopy(), que cada estructura implementa asumiendo que el lock
 *   ya está tomado.
 * - **Persistencia**: write() y read() usan los operadores de ContainerIO.h,
 *   que leen y escriben el formato plano <tt>[(v,ref),(v,ref),...]</tt>.
 * - **Recorrido**: hereda de ForwardIterable (begin/end, call, FirstThat...).
 *   Los recorridos con iteradores no toman el mutex.
 *
 * @tparam Traits  Traits de la estructura: value_type, Node, Compare,
 *                 ForwardIterator y ConstForwardIterator.
 * @tparam Derived Clase concreta (CRTP); fija el tipo que reciben copy(),
 *                 operator= e internalCopy().
 *
 * @see ContainerIO.h, ForwardIterable
 */
template <typename Traits, typename Derived>
class Container :
    public ForwardIterable<Traits> {

public:

    using value_type            = typename Traits::value_type;   ///< Tipo del valor almacenado.
    using Node                  = typename Traits::Node;         ///< Tipo de nodo de la estructura.
    using Compare               = typename Traits::Compare;      ///< Comparador que define el orden.
    using Delim                 = typename Node::Delim;          ///< Tipo de los delimitadores de E/S.

    using ForwardIterator       = typename ForwardIterable<Traits>::ForwardIterator;        ///< Iterador mutable.
    using ConstForwardIterator  = typename ForwardIterable<Traits>::ConstForwardIterator;   ///< Iterador de solo lectura.

protected:

    mutable std::mutex  m_mutex;   ///< Protege la estructura en las operaciones públicas.
    Compare m_comp;                ///< Comparador de la estructura.

    /**
     * @brief Inserta el par (sin tomar el mutex).
     * @param value Valor a insertar.
     * @param ref   Referencia asociada (Ref = long long).
     */
    virtual void internalPush(const value_type& value, Ref ref)   = 0;
    /**
     * @brief Borra el par (sin tomar el mutex); si no existe no hace nada.
     * @param value Valor a borrar.
     * @param ref   Referencia del par a borrar.
     */
    virtual void internalRemove(const value_type& value, Ref ref) = 0;
    /// @brief Vacía la estructura (sin tomar el mutex).
    virtual void internalClear()                        = 0;

    /**
     * @brief Copia la parte común (vacía esta estructura y copia el comparador).
     *
     * Las derivadas la redefinen para copiar sus datos y llaman a esta
     * primero. Se ejecuta con los mutex de ambas estructuras tomados.
     *
     * @param another Estructura de origen.
     * @return Referencia a esta estructura.
     */
    virtual Container& internalCopy(const Derived& another) {
        if (this == &another)
            return *this;

        internalClear();

        m_comp = another.getComp();

        return *this;
    }

public:

    /// @brief Crea un contenedor vacío.
    Container()                 = default;
    /// @brief Destructor virtual.
    virtual ~Container()        = default;
    /// @brief Indica si no hay elementos. @return true si está vacío.
    virtual bool empty() const  = 0;

    /// @brief Comparador de la estructura. @return Copia del comparador.
    Compare getComp() const { return m_comp; }

    /**
     * @brief Inserta el par (value, ref) tomando el mutex.
     * @param value Valor a insertar.
     * @param ref   Referencia asociada.
     */
    virtual void push(const value_type& value, Ref ref) {
        scoped_lock lock(m_mutex);
        internalPush(value, ref);
    }

    /**
     * @brief Borra el par (value, ref) tomando el mutex; si no existe no hace nada.
     * @param value Valor a borrar.
     * @param ref   Referencia del par a borrar.
     */
    virtual void remove(const value_type& value, Ref ref) {
        scoped_lock lock(m_mutex);
        internalRemove(value, ref);
    }

    /// @brief Vacía la estructura tomando el mutex.
    void clear() {
        scoped_lock lock(m_mutex);
        internalClear();
    }

    /**
     * @brief Escribe el contenido en formato plano <tt>[(v,ref),...]</tt>.
     * @param os Flujo de salida (consola o archivo).
     * @return El mismo flujo.
     */
    std::ostream&   write(std::ostream& os)   { return os << *this; }
    /**
     * @brief Reemplaza el contenido por el leído en formato <tt>[(v,ref),...]</tt>.
     * @param is Flujo de entrada (consola o archivo).
     * @return El mismo flujo.
     */
    std::istream&   read(std::istream& is)    { return is >> *this; }
    /**
     * @brief Copia profunda de @p other; equivale a operator=.
     * @param other Estructura de origen.
     * @return Referencia a esta estructura.
     */
    Container&      copy(const Derived& other){ return *this = other; }

    /// @brief Escritura en formato <tt>[(v,ref),...]</tt> (definida en ContainerIO.h).
    friend std::ostream& operator<< <Traits, Derived>(std::ostream&, const Container<Traits, Derived>&);
    /// @brief Lectura en formato <tt>[(v,ref),...]</tt> (definida en ContainerIO.h).
    friend std::istream& operator>> <Traits, Derived>(std::istream&, Container<Traits, Derived>&);

    /**
     * @brief Copia profunda tomando los mutex de destino y origen.
     *
     * scoped_lock con dos mutex usa un algoritmo anti-deadlock, así que
     * <tt>a = b</tt> y <tt>b = a</tt> en paralelo no se traban. La
     * autoasignación se descarta antes: bloquear dos veces el mismo
     * std::mutex sería un deadlock. El mutex del origen se toma a través de
     * Container porque varias derivadas redeclaran @c m_mutex con @c using y
     * por el tipo derivado no sería accesible.
     *
     * @param another Estructura de origen.
     * @return Referencia a esta estructura.
     */
    Container& operator=(const Derived& another) {
        const Container& source = another;
        if (this == &source)
            return *this;

        scoped_lock lock(m_mutex, source.m_mutex);
        return internalCopy(another);
    }
};
#endif // __CONTAINER_H__