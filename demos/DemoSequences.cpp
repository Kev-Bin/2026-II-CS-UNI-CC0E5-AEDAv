// Demos de secuencias: Vector (incluida la prueba de concurrencia) y listas.

#include <thread>
#include "Demos.h"
#include "Suites.h"
#include "../containers/containers/Lists/linkedlist.h"
#include "../containers/containers/Lists/CircularLinkedList.h"
#include "../containers/containers/Lists/DoublyLinkedList.h"
#include "../containers/containers/Lists/CircularDoublyLinkedList.h"

void DemoVector() {
    ResetFile("vector.txt");
    // El constructor initializer_list arma el Vector inicial de una vez
    Vector<TX> vec({{0, 10}, {1, 11}, {2, 12}, {3, 13}, {4, 14}});
    TestPushAndPersist(vec, kVectorExtra, "vector.txt");
    TestTraversal(vec);

    ResetFile("vector_str.txt");
    Vector<string> strVec;
    TestPushAndPersist(strVec, {{"Hello", 1}, {"World", 2}}, "vector_str.txt");
    TestTraversal(strVec);
}

// Insertamos muchos elementos concurrentemente y comparamos cuantos deberian
// haber entrado contra cuantos entraron realmente. Si pushBack no estuviera
// sincronizado (sin el mutex actual) esto perderia inserciones o crashearia;
// con el mutex protegiendo pushBack/resize deberia dar siempre 0 perdidas.
void DemoRaceCondition() {
    const size_t N        = 200000;
    const int    NThreads = 5;

    Vector<TX> vec;

    // NThreads workers insertando en paralelo sobre el mismo Vector, cada uno
    // con un subconjunto entrelazado (stride). El i-esimo elemento es (i, i).
    thread workers[NThreads];
    for (int t = 0; t < NThreads; ++t) {
        workers[t] = thread([&vec, N, NThreads, t]() {
            for (size_t i = t; i < N; i += NThreads)
                vec.pushBack(static_cast<TX>(i), static_cast<Ref>(i));
        });
    }
    for (auto& worker : workers)
        worker.join();

    long long expectedSum = 0;
    for (size_t i = 0; i < N; ++i) expectedSum += static_cast<TX>(i);

    long long actualSum = 0;
    for (size_t i = 0; i < vec.size(); ++i) actualSum += vec[i].getValue();

    cout << "DemoRaceCondition: se esperaban " << N << " elementos, "
         << "el Vector quedo con " << vec.size() << endl;
    cout << "  suma esperada = " << expectedSum
         << ", suma obtenida = " << actualSum << endl;

    if (vec.size() != N || actualSum != expectedSum)
        cout << "  *** Race condition detectada: se perdieron inserciones (pushBack / resize sin sincronizar) ***" << endl;
    else
        cout << "  No se perdio ningun elemento: el mutex de pushBack/resize "
             << "sincroniza correctamente las inserciones concurrentes" << endl;
}

void DemoLinkedList() {
    ListSuite<LinkedList<LinkedListAscTraits<TX>>>("LinkedList", "linkedlist.txt");
}

void DemoCircularLinkedList() {
    ListSuite<CircularLinkedList<LinkedListAscTraits<TX>>>("CircularLinkedList", "circularlinkedlist.txt");
}

void DemoDoublyLinkedList() {
    ListSuite<DoublyLinkedList<DoublyLinkedListAscTraits<TX>>>("DoublyLinkedList", "doublylinkedlist.txt");
}

void DemoCircularDoublyLinkedList() {
    ListSuite<CircularDoublyLinkedList<CircularDoublyLinkedListAscTraits<TX>>>(
        "CircularDoublyLinkedList", "circulardoublylinkedlist.txt");
}
