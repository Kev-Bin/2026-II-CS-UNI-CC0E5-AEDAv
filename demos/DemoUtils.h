#ifndef __DEMO_UTILS_H__
#define __DEMO_UTILS_H__

// Capa 0 de las demos: presentacion, archivos, carga de datos y operaciones
// sobre nodos. No sabe nada de ninguna estructura en particular; las capas
// superiores (CapabilityTests.h, Suites.h) se construyen encima de esto.

#include <iostream>
#include <fstream>
#include <string>
#include <string_view>
#include "../types.h"
#include "../containers/GeneralNode.h"
#include "../containers/containers/vector.h"
#include "../containers/IO/ContainerIO.h"

using namespace std;

template <typename Traits> class BTree;
template <typename Traits> class BStarTree;
template <typename Traits> class BPlusTree;

// --------------------------------------------------------------------------
// Forma de impresion
// --------------------------------------------------------------------------

// Los arboles se imprimen en varias lineas (dibujo del arbol); las secuencias
// en una sola. Los arboles binarios se reconocen por inOrder(); el BTree se
// marca explicitamente.
template <typename C>
inline constexpr bool kTreeShaped = requires(C& c) { c.inOrder(); };

template <typename Traits>
inline constexpr bool kTreeShaped<BTree<Traits>> = true;

template <typename Traits>
inline constexpr bool kTreeShaped<BStarTree<Traits>> = true;

template <typename Traits>
inline constexpr bool kTreeShaped<BPlusTree<Traits>> = true;

// true si el container se puede recorrer hacia atras (rbegin/rend, rcall).
template <typename C>
concept Reversible = requires(C& c) { c.rbegin(); c.rend(); };

// --------------------------------------------------------------------------
// Presentacion
// --------------------------------------------------------------------------

inline void Section(string_view title) { cout << "-- " << title << " --\n"; }

// "label:" seguido del container, en la misma linea indentada (secuencias)
// o debajo (arboles).
template <typename C>
void Show(string_view label, const C& container) {
    cout << label << (kTreeShaped<C> ? ":\n" : ":\n\t") << container << endl;
}

template <typename Node>
void PrintNode(Node& node, ostream& os) { os << node << " "; }

// Imprime "label:\n\t[n1 n2 ...]" recorriendo con call() (hacia adelante).
template <typename C>
void PrintForward(string_view label, C& container) {
    cout << label << ":\n\t[";
    container.call(PrintNode<typename C::Node>, cout);
    cout << "]" << endl;
}

// Igual que PrintForward pero con rcall() (hacia atras).
template <typename C>
void PrintBackward(string_view label, C& container) {
    cout << label << ":\n\t[";
    container.rcall(PrintNode<typename C::Node>, cout);
    cout << "]" << endl;
}

// Imprime cualquier cosa recorrible con range-based for: un container o un
// rango como tree.inOrder().
template <typename Range>
void PrintIterated(string_view label, Range&& range) {
    cout << label << ":\n\t[";
    for (auto&& node : range)
        cout << node << " ";
    cout << "]" << endl;
}

// --------------------------------------------------------------------------
// Archivos
// --------------------------------------------------------------------------

// Deja el archivo vacio; los tests luego acumulan estados en modo append.
inline void ResetFile(const string& filename) { ofstream(filename, ios::trunc).close(); }

template <typename C>
void AppendTo(const string& filename, C& container) {
    ofstream of(filename, ios::app);
    container.write(of);
    of << endl;
}

template <typename C>
void LoadInto(const string& filename, C& container) {
    ifstream in(filename);
    in >> container;
}

// --------------------------------------------------------------------------
// Carga de datos
// --------------------------------------------------------------------------

// Coleccion de parejas (valor, ref) para alimentar un Container. Se usa el
// Vector del proyecto: cada Node ya guarda exactamente (valor, ref) y se
// construye con la misma sintaxis {{v, r}, ...}.
template <typename Container>
using Elements = Vector<typename Container::value_type>;

// Inserta cada pareja con push(), una por una.
template <typename Container>
void InsertElements(Container& container, const Elements<Container>& values) {
    for (size_t i = 0; i < values.size(); ++i)
        container.push(values[i].getValue(), values[i].getRef());
}

// Agrega cada pareja al final de la secuencia con pushBack().
template <typename Container>
void PushBackElements(Container& container, const Elements<Container>& values) {
    for (size_t i = 0; i < values.size(); ++i)
        container.pushBack(values[i].getValue(), values[i].getRef());
}

// Inserta cada pareja en su posicion ordenada con insert() (listas).
template <typename Container>
void InsertOrdered(Container& container, const Elements<Container>& values) {
    for (size_t i = 0; i < values.size(); ++i)
        container.insert(values[i].getValue(), values[i].getRef());
}

// --------------------------------------------------------------------------
// Operaciones sobre nodos (para ApplyFunction / FirstThat)
// --------------------------------------------------------------------------

inline void AddOne(GeneralNode<TX>& node) { node.getValue() += 1; }

template <typename T>
void AddX(GeneralNode<T>& node, T x) { node.getValue() += x; }

inline void Square(GeneralNode<TX>& node) { node.getValue() *= node.getValue(); }

// Predicado generico: true si el valor del nodo es mayor que 'threshold'.
template <typename Node, typename T>
bool IsGreaterThan(Node& node, T threshold) { return node.getValue() > threshold; }

#endif // __DEMO_UTILS_H__
