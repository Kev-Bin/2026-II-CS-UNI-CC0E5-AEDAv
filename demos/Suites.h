#ifndef __SUITES_H__
#define __SUITES_H__

// Capa 2 de las demos: guiones por familia de estructuras. Cada suite arma
// la secuencia de pruebas comun a su familia combinando los tests de
// CapabilityTests.h; las demos (capa 3) solo eligen los tipos, los archivos
// y agregan lo especifico de cada estructura.

#include <exception>
#include "CapabilityTests.h"

// Fabrica por defecto: construye el container sin argumentos. Las estructuras
// que necesitan argumentos (p. ej. el orden de un BTree) pasan su propia
// lambda a la suite.
template <typename C>
struct DefaultMake {
    C operator()() const { return C{}; }
};

// Extras por defecto: ninguno.
struct NoExtras {
    template <typename C>
    void operator()(C&) const {}
};

// --------------------------------------------------------------------------
// Listas: LinkedList, CircularLinkedList, DoublyLinkedList, ...
// --------------------------------------------------------------------------

template <typename L>
void ListSuite(const string& name, const string& filename) {
    ResetFile(filename);

    Section("PRUEBAS DE PUSH");
    L list;
    TestPushAndPersist(list, kListSeed, filename);
    TestTraversal(list);

    Section("PRUEBAS DE PUSH_BACK");
    PushBackElements(list, kSequenceSeed);
    Show(name + " luego de 5 pushBack", list);

    Section("PRUEBAS DE INSERT");
    InsertOrdered(list, kListInserts);
    Show(name + " luego de 3 inserts", list);

    Section("PRUEBAS DE APPLY FUNCTION");
    TestApply(list, name);

    Section("PRUEBAS DE CLEAR Y REINSERCION");
    TestClearRefill(list, name);

    Section("PRUEBAS DE LECTURA");
    L loaded;
    TestReadBack(loaded, name, filename);
}

// --------------------------------------------------------------------------
// Heaps: MinHeap, MaxHeap
// --------------------------------------------------------------------------

// Extrae todos los elementos del heap mostrando cada uno y lo que queda.
template <typename H>
void DrainHeap(H& heap) {
    while (!heap.empty()) {
        auto node = heap.pop();
        cout << "\tExtraido: " << node << " | Heap restante: " << heap << endl;
    }
}

template <typename H>
void HeapSuite(const string& name, const string& filename) {
    ResetFile(filename);

    Section("PRUEBAS DE PUSH (" + name + ")");
    H heap;
    TestPushAndPersist(heap, kHeapSeed, filename);

    Section("PRUEBAS DE RECORRIDO");
    TestTraversal(heap);

    Section("PRUEBAS DE APPLY FUNCTION");
    TestApply(heap, name);

    Section("PRUEBAS DE POP");
    DrainHeap(heap);

    Section("PRUEBA DE HEAP VACIO");
    try {
        heap.pop();
    } catch (const std::exception& e) {
        cout << "Excepcion esperada: " << e.what() << endl;
    }

    Section("PRUEBAS DE CLEAR Y REINSERCION");
    TestClearRefill(heap, name);

    Section("PRUEBAS DE LECTURA");
    H loaded;
    TestReadBack(loaded, name, filename);

    Section("EXTRACCION DEL HEAP LEIDO");
    DrainHeap(loaded);
}

// --------------------------------------------------------------------------
// Arboles ordenados: BinarySearchTree, AVLTree, BTree, HashTable
// --------------------------------------------------------------------------

// Prueba un arbol en orden ascendente y descendente con los mismos datos.
// 'filePrefix' genera "<prefijo>_asc.txt" y "<prefijo>_desc.txt".
// 'extras' recibe el arbol ascendente despues de los recorridos, para las
// pruebas propias de cada estructura.
template <typename AscTree, typename DescTree,
          typename MakeAsc  = DefaultMake<AscTree>,
          typename MakeDesc = DefaultMake<DescTree>,
          typename Extras   = NoExtras>
void OrderedSuite(const string& name, const string& filePrefix,
                  MakeAsc makeAsc = {}, MakeDesc makeDesc = {}, Extras extras = {}) {
    const string ascFilename  = filePrefix + "_asc.txt";
    const string descFilename = filePrefix + "_desc.txt";
    ResetFile(ascFilename);
    ResetFile(descFilename);

    Section("PRUEBAS DE INSERT (" + name + " ASCENDING)");
    AscTree ascTree = makeAsc();
    TestPushAndPersist(ascTree, kTreeSeed, ascFilename);

    Section("PRUEBAS DE INSERT (" + name + " DESCENDING)");
    DescTree descTree = makeDesc();
    TestPushAndPersist(descTree, kTreeSeed, descFilename);

    Section("PRUEBAS DE RECORRIDO (" + name + " ASCENDING)");
    TestTraversal(ascTree);

    Section("PRUEBAS DE RECORRIDO (" + name + " DESCENDING)");
    TestTraversal(descTree);

    extras(ascTree);

    Section("PRUEBAS DE REINSERCION");
    InsertElements(ascTree, kTreeExtra);
    Show(name + " luego de 3 inserts", ascTree);

    TestCopyMove(ascTree, name);

    Section("PRUEBAS DE CLEAR Y REINSERCION");
    TestClearRefill(ascTree, name);

    Section("PRUEBAS DE LECTURA");
    AscTree loaded = makeAsc();
    TestReadBack(loaded, name, ascFilename);

    AscTree empty = makeAsc();
    TestEmpty(empty);
}

#endif // __SUITES_H__
