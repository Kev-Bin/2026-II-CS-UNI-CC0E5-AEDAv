#ifndef __CAPABILITY_TESTS_H__
#define __CAPABILITY_TESTS_H__

// Capa 1 de las demos: un test por capacidad de un Container (insertar y
// persistir, recorrer, aplicar funciones, limpiar, copiar/mover, leer desde
// archivo, estado vacio). Cada test es generico y se adapta a lo que el
// container sabe hacer (p. ej. TestTraversal solo recorre hacia atras si el
// container es Reversible). Las suites (Suites.h) los combinan.

#include <exception>
#include <utility>
#include "DemoUtils.h"
#include "Fixtures.h"

// Inserta 'values' con push() y muestra el container con write() y con
// operator<<. Ademas agrega ese estado al final de 'filename'.
template <typename C>
void TestPushAndPersist(C& container, const Elements<C>& values, const string& filename) {
    InsertElements(container, values);

    cout << "Container using write():\n\t";
    container.write(cout);
    cout << endl;

    AppendTo(filename, container);

    cout << "Container using cout directly:\n\t" << container << endl;
}

// FirstThat(): primer nodo cuyo valor sea mayor que el del primer elemento.
// Si ninguno lo es (p. ej. orden descendente) FirstThat lanza y se reporta
// aqui mismo, para que ningun llamador tenga que capturar.
template <typename C>
void TestFirstThat(C& container) {
    using Node       = typename C::Node;
    using value_type = typename C::value_type;

    if (container.empty())
        return;

    value_type threshold = (*container.begin()).getValue();

    try {
        Node& found = container.FirstThat(IsGreaterThan<Node, value_type>, threshold);
        cout << "FirstThat (primer valor > " << threshold << "):\n\t" << found << endl;
    } catch (const std::exception& e) {
        cerr << "FirstThat: " << e.what() << endl;
    }
}

// Recorrido hacia adelante con call() y con iteradores; hacia atras con
// rcall() solo si el container lo soporta. Termina con FirstThat().
template <typename C>
void TestTraversal(C& container) {
    PrintForward("Forward traversal (call)", container);
    PrintIterated("Forward traversal (iteradores)", container);
    if constexpr (Reversible<C>)
        PrintBackward("Backward traversal (rcall)", container);
    TestFirstThat(container);
}

// ApplyFunction() con AddOne, AddX(10) y Square. Las tres son crecientes
// para valores no negativos, asi que no rompen el orden de listas y heaps.
template <typename C>
void TestApply(C& container, const string& name) {
    container.ApplyFunction(AddOne);
    Show(name + " tras AddOne", container);
    container.ApplyFunction(AddX<TX>, TX(10));
    Show(name + " tras AddX(10)", container);
    container.ApplyFunction(Square);
    Show(name + " tras Square", container);
}

// clear() y luego reinsercion de kRefill.
template <typename C>
void TestClearRefill(C& container, const string& name) {
    container.clear();
    Show(name + " luego de clear", container);
    InsertElements(container, kRefill);
    Show(name + " luego de reinsertar", container);
}

// Copy constructor (la copia es independiente del original) y move
// constructor.
template <typename C>
void TestCopyMove(C& container, const string& name) {
    Section("PRUEBAS DE COPY CONSTRUCTOR");
    C copied(container);
    Show(name + " original", container);
    Show(name + " copiado", copied);
    copied.push(20, 30);
    Show(name + " copiado luego de insertar 20", copied);
    Show(name + " original (sin cambios)", container);

    Section("PRUEBAS DE MOVE CONSTRUCTOR");
    C moved(std::move(copied));
    Show(name + " movido", moved);
}

// Lee 'filename' sobre 'loaded' (recibido ya construido, p. ej. un BTree con
// un orden especifico), lo muestra y lo recorre.
template <typename C>
void TestReadBack(C& loaded, const string& name, const string& filename) {
    LoadInto(filename, loaded);
    Show(name + " leido desde archivo", loaded);
    Section("RECORRIDOS DEL CONTAINER LEIDO");
    TestTraversal(loaded);
}

// Un container recien construido: se imprime vacio y begin() == end().
template <typename C>
void TestEmpty(C& empty) {
    Section("PRUEBAS DE CONTAINER VACIO");
    Show("Container vacio", empty);
    cout << "begin() == end(): " << (empty.begin() == empty.end()) << endl;
}

#endif // __CAPABILITY_TESTS_H__
