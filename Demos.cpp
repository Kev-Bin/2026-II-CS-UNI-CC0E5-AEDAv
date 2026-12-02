
#include <iostream>
#include <fstream> // ofstream para escribir en archivo
#include <string>
#include <thread>
#include <vector>
#include "foreach.h"
#include "containers/Container.h"
#include "containers/IO/ContainerIO.h"
#include "containers/containers/vector.h"
#include "containers/containers/Lists/linkedlist.h"
#include "containers/containers/Lists/CircularLinkedList.h"
#include "containers/containers/Lists/DoublyLinkedList.h"
#include "containers/containers/Lists/CircularDoublyLinkedList.h"
#include "containers/containers/Heap.h"
#include "containers/containers/Trees/Binary Trees/BinarySearchTree.h"
#include "containers/containers/Trees/Binary Trees/AVLTree.h"
#include "containers/containers/Trees/BTree/BTree.h"
#include "containers/containers/Trees/HashTable.h"
#include "containers/containers/Trees/MerkleTree.h"
#include "Demos.h"
using namespace std;

void AddOne(GeneralNode<TX> &node) {
    node.getValue() += 1;
}

template <typename T>
void AddX(GeneralNode<T> &node, T x) {
    node.getValue() += x;
}

void Square(GeneralNode<TX> &node) {
    node.getValue() *= node.getValue();
}

// Predicado generico para FirstThat/call: true si el valor del nodo es
// mayor que 'threshold'. Generico en Node y T para servir tanto a
// Vector<TX> (int) como a Vector<string>.
template <typename Node, typename T>
bool IsGreaterThan(Node &node, T threshold) {
    return node.getValue() > threshold;
}

template <typename Node>
void PrintNode(Node &node, ostream &os) {
    os << node << " ";
}
const int NThreads = 5;

// Inserta secuencialmente cada pareja (valor, ref) de 'values' en el
// Container, una por una. La insercion concurrente queda aislada en
// DemoRaceCondition(), que es donde se estudia esa problematica.
template <typename Container>
void InsertElements(Container &container,
                     const vector<pair<typename Container::value_type, Ref>> &values) {
    for (const auto &v : values)
        container.push(v.first, v.second);
}

template <typename Container>
void TestContainer(Container &container,
                    const vector<pair<typename Container::value_type, Ref>> &values,
                    const string &filename) {
    InsertElements(container, values);

    // Impresion usando write()
    cout << "Container using write():\n\t";
    container.write(cout);
    cout << endl;

    // Escritura hacia un archivo, en modo append para acumular cada estado
    // (el archivo se deja vacio una vez al inicio, ver DemoVector)
    ofstream of(filename, ios::app);
    container.write(of);
    of << endl;
    of.close();

    // Escritura en pantalla usando cout directamente (operator<<)
    cout << "Container using cout directly:\n\t";
    cout << container << endl;
}

// Prueba los recorridos del Container hacia adelante (begin/end) y hacia
// atras (rbegin/rend) solamente, imprimiendo los elementos en cada sentido.
template <typename Container>
void TestTraversal(Container &container) {
    using Node          = typename Container::Node;
    using value_type    = typename Container::value_type;

    cout << "Forward traversal:\n\t[";
    container.call(PrintNode<Node>, cout);
    cout << "]" << endl;

    cout << "Backward traversal:\n\t[";
    container.rcall(PrintNode<Node>, cout);
    cout << "]" << endl;

    // Prueba de call()/FirstThat() con valor de retorno: busca el primer
    // nodo cuyo valor sea mayor que el del primer elemento del container.
    if (!container.empty()) {
        value_type threshold = container.begin()->getValue();

        try {
            Node& found = container.FirstThat(IsGreaterThan<Node, value_type>, threshold);

            cout << "FirstThat (primer valor > " << threshold
                << "):\n\t" << found << endl;

        } catch (const std::exception& e) {
            cerr << "FirstThat: " << e.what() << endl;
        }
    }
}

// Prueba los recorridos hacia únicamente hacia adelante, especialmente para una LinkedList
template <typename Container>
void TestForwardTraversal(Container &container){
    using Node = typename Container::Node;

    cout << "Prueba de función call con std::cout para el contenedor:\n\t[";
    container.call(PrintNode<Node>, cout);
    cout << "]" << endl;

    cout << "Prueba de uso de iteradores para impresión del contenedor:\n\t[";
    for (auto &&node : container)
        cout << node << " ";
    cout << "]" << endl;

    // Prueba de FirstThat(): primer nodo cuyo valor sea mayor que el primero
    Node threshold{};
    bool first = true;

    const Node& found = container.cFirstThat([&](const Node& node) {
        if (first) {
            threshold = node;
            first = false;
            return false;
        }

        return node.getValue() > threshold.getValue();
    });
    cout << "FirstThat (primer valor > " << threshold << "):\n\t" << found << endl;

}

void DemoVector() {
    // Dejamos los archivos vacios para que TestContainer acumule (append)
    // el estado del container tras cada paso
    ofstream("vector.txt", ios::trunc).close();

    // Cada elemento es una pareja (valor, ref) que se guarda en un Node;
    // el constructor initializer_list arma el Vector inicial de una vez
    Vector<TX> vec({{0, 10}, {1, 11}, {2, 12}, {3, 13}, {4, 14}});
    TestContainer(vec, {{5, 15}, {6, 16}, {7, 17}, {8, 18}, {9, 19}}, "vector.txt");
    TestTraversal(vec);

    ofstream("vector_str.txt", ios::trunc).close();
    Vector<string> strVec;
    TestContainer(strVec, {{"Hello", 1}, {"World", 2}}, "vector_str.txt");
    TestTraversal(strVec);
}

// Insertamos muchos elementos (generados en un loop, no a mano)
// concurrentemente y comparamos cuantos deberian haber entrado contra
// cuantos entraron realmente. Si pushBack no estuviera sincronizado
// (sin el mutex/lock_guard actual) esto perderia inserciones o crashearia;
// con el mutex protegiendo pushBack/resize, deberia dar siempre 0 perdidas.
void DemoRaceCondition() {
    const size_t N = 200000;

    vector<pair<TX, Ref>> values(N);
    for (size_t i = 0; i < N; ++i)
        values[i] = {static_cast<TX>(i), static_cast<Ref>(i)};

    Vector<TX> vec;

    // Insercion concurrente: NThreads workers insertando en paralelo sobre
    // el mismo Vector, cada uno con un subconjunto entrelazado (stride)
    size_t n = values.size();
    vector<thread> workers;
    for (int t = 0; t < NThreads; ++t) {
        workers.emplace_back([&vec, &values, n, t](){
            for (size_t i = t; i < n; i += NThreads)
                vec.pushBack(values[i].first, values[i].second);
        });
    }
    for (auto &worker : workers)
        worker.join();

    long long expectedSum = 0;
    for (auto &v : values) expectedSum += v.first;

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

// TODO: Implementar DemoLinkedList() para probar la lista enlazada y sus iteradores.
void DemoLinkedList()
{
    using IntLinkedList = LinkedList<LinkedListAscTraits<TX>>;

    ofstream("linkedlist.txt", ios::trunc).close();

    // Pruebas de pushback
    cout <<"--PRUEBAS DE PUSHBACK--\n";
    IntLinkedList list;
    TestContainer(list, {{5, 15}, {1, 11}, {8, 18}, {3, 13}}, "linkedlist.txt");
    TestForwardTraversal(list);

    auto elements = std::vector<pair<TX, Ref>>({{0, 10}, {1, 11}, {2, 12}, {3, 13}, {4, 14}});
    for(auto& e : elements)
        list.pushBack(e.first, e.second);

    // Pruebas de insert
    cout <<"-- PRUEBAS DE INSERT --\n";
    list.insert(4, 12);
    list.insert(11, 20);
    list.insert(7, 6);
    cout << "LinkedList luego de hacer 3 inserts:\n\t" << list << endl;

    // Prueba de apply function
    cout <<"-- PRUEBA DE APPLY FUNCTION --\n";
    list.ApplyFunction(AddOne);
    cout << "LinkedList tras usar Add One a sus elementos:\n\t" << list << endl;
    list.ApplyFunction(AddX<TX>, TX(10));
    cout << "LinkedList tras usar AddX(10) a sus elementos:\n\t" << list << endl;

    // Prueba de clear
    cout <<"-- PRUEBAS DE CLEAR --\n";
    list.clear();
    cout << "LinkedList luego de usar clear:\n\t" << list << endl;
    list.pushBack(10, 2);
    cout << "LinkedList luego de un nuevo pushBack:\n\t" << list << endl;

    // Prueba de lectura
    cout <<"-- PRUEBA DE LECTURA --\n";
    IntLinkedList new_list;
    ifstream in("linkedlist.txt");
    in >> new_list;
    in.close();
    cout << "LinkedList leida desde archivo:\n\t" << new_list << endl;
    TestForwardTraversal(new_list);
}

void DemoCircularLinkedList()
{
    using IntCircularLinkedList = CircularLinkedList<LinkedListAscTraits<TX>>;

    ofstream("circularlinkedlist.txt", ios::trunc).close();

    // Pruebas de pushback
    cout <<"-- PRUEBAS DE PUSHBACK --\n";
    IntCircularLinkedList list;
    TestContainer(list, {{5, 15}, {1, 11}, {8, 18}, {3, 13}}, "circularlinkedlist.txt");
    TestForwardTraversal(list);

    auto elements = std::vector<pair<TX, Ref>>({{0, 10}, {1, 11}, {2, 12}, {3, 13}, {4, 14}});
    for(auto& e : elements)
        list.pushBack(e.first, e.second);
    cout << "CircularLinkedList luego de hacer 5 pushback:\n\t" << list << endl;
    
    // Pruebas de insert
    cout <<"-- PRUEBAS DE INSERT --\n";
    list.insert(4, 12);
    list.insert(11, 20);
    list.insert(7, 6);
    cout << "CircularLinkedList luego de hacer 3 inserts:\n\t" << list << endl;

    // Prueba de apply function
    cout <<"-- PRUEBA DE APPLY FUNCTION --\n";
    list.ApplyFunction(AddOne);
    cout << "CircularLinkedList tras usar Add One a sus elementos:\n\t" << list << endl;
    list.ApplyFunction(AddX<TX>, TX(10));
    cout << "CircularLinkedList tras usar AddX(10) a sus elementos:\n\t" << list << endl;

    // Prueba de clear
    cout <<"-- PRUEBAS DE CLEAR Y REINSERCION --\n";
    list.clear();
    cout << "CircularLinkedList luego de usar clear:\n\t" << list << endl;
    list.pushBack(10, 2);
    cout << "CircularLinkedList luego de reinsertar:\n\t" << list << endl;

    // Prueba de lectura
    cout <<"-- PRUEBA DE LECTURA --\n";
    IntCircularLinkedList new_list;
    ifstream in("circularlinkedlist.txt");
    in >> new_list;
    in.close();
    cout << "CircularLinkedList leida desde archivo:\n\t" << new_list << endl;
    TestForwardTraversal(new_list);
}

void DemoDoublyLinkedList()
{
    using IntDoublyLinkedList = DoublyLinkedList<DoublyLinkedListAscTraits<TX>>;

    ofstream("doublylinkedlist.txt", ios::trunc).close();

    cout << "-- PRUEBAS DE PUSH_BACK --\n";
    IntDoublyLinkedList list;
    TestContainer(list, {{5, 15}, {1, 11}, {8, 18}, {3, 13}}, "doublylinkedlist.txt");
    TestForwardTraversal(list);

    cout << "-- PRUEBAS DE INSERT --\n";
    list.insert(4, 12);
    list.insert(11, 20);
    list.insert(7, 6);
    cout << "DoublyLinkedList luego de hacer 3 inserts:\n\t" << list << endl;

    cout << "Backward traversal:\n\t[";
    list.rcall(PrintNode<typename IntDoublyLinkedList::Node>, cout);
    cout << "]" << endl;

    cout << "-- PRUEBAS DE APPLY FUNCTION --\n";
    list.ApplyFunction(AddOne);
    cout << "DoublyLinkedList tras usar AddOne:\n\t" << list << endl;

    cout << "-- PRUEBAS DE CLEAR Y REINSERCION --\n";
    list.clear();
    cout << "DoublyLinkedList luego de clear:\n\t" << list << endl;
    list.pushBack(10, 2);
    list.pushBack(5, 1);
    cout << "DoublyLinkedList luego de reinsertar:\n\t" << list << endl;

    cout << "-- PRUEBA DE LECTURA --\n";
    IntDoublyLinkedList loadedList;
    ifstream in("doublylinkedlist.txt");
    in >> loadedList;
    in.close();
    cout << "DoublyLinkedList leida desde archivo:\n\t" << loadedList << endl;
    TestForwardTraversal(loadedList);
}

void DemoCircularDoublyLinkedList()
{
    using IntCircularDoublyLinkedList =
        CircularDoublyLinkedList<CircularDoublyLinkedListAscTraits<TX>>;

    ofstream("circulardoublylinkedlist.txt", ios::trunc).close();

    cout << "-- PRUEBAS DE PUSH_BACK --\n";
    IntCircularDoublyLinkedList list;
    TestContainer(list, {{5, 15}, {1, 11}, {8, 18}, {3, 13}},
                  "circulardoublylinkedlist.txt");
    TestForwardTraversal(list);

    cout << "-- PRUEBAS DE INSERT --\n";
    list.insert(4, 12);
    list.insert(11, 20);
    list.insert(7, 6);
    cout << "CircularDoublyLinkedList luego de insertar:\n\t" << list << endl;

    cout << "Backward traversal:\n\t[";
    list.rcall(PrintNode<typename IntCircularDoublyLinkedList::Node>, cout);
    cout << "]" << endl;

    cout << "-- PRUEBAS DE APPLY FUNCTION --\n";
    list.ApplyFunction(AddOne);
    cout << "CircularDoublyLinkedList tras usar AddOne:\n\t" << list << endl;

    cout << "-- PRUEBAS DE CLEAR Y REINSERCION --\n";
    list.clear();
    cout << "CircularDoublyLinkedList luego de clear:\n\t" << list << endl;
    list.pushBack(10, 2);
    list.pushBack(5, 1);
    cout << "CircularDoublyLinkedList despues de reinsertar:\n\t" << list << endl;

    cout << "-- PRUEBA DE LECTURA --\n";
    IntCircularDoublyLinkedList loadedList;
    ifstream in("circulardoublylinkedlist.txt");
    in >> loadedList;
    in.close();
    cout << "CircularDoublyLinkedList leida desde archivo:\n\t" << loadedList << endl;
    TestForwardTraversal(loadedList);
    cout << "Backward traversal de la lista leida:\n\t[";
    loadedList.rcall(PrintNode<typename IntCircularDoublyLinkedList::Node>, cout);
    cout << "]" << endl;
}

void DemoHeap() {
    using IntMinHeap = MinHeap<TX>;
    using IntMaxHeap = MaxHeap<TX>;

    ofstream("minheap.txt", ios::trunc).close();
    ofstream("maxheap.txt", ios::trunc).close();

    // Pruebas de pushBack
    cout << "-- PRUEBAS DE PUSH_BACK (MIN HEAP) --\n";
    IntMinHeap minHeap;
    TestContainer(minHeap, {{5, 15}, {1, 11}, {8, 18}, {3, 13},
                            {9, 19}, {2, 12}, {7, 17}}, "minheap.txt");

    cout << "-- PRUEBAS DE PUSH_BACK (MAX HEAP) --\n";
    IntMaxHeap maxHeap;
    TestContainer(maxHeap, {{5, 15}, {1, 11}, {8, 18}, {3, 13},
                            {9, 19}, {2, 12}, {7, 17}}, "maxheap.txt");

    // Pruebas de recorrido
    cout << "-- PRUEBAS DE RECORRIDO --\n";

    cout << "MinHeap recorrido hacia adelante:\n\t[";
    minHeap.call(PrintNode<typename IntMinHeap::Node>, cout);
    cout << "]" << endl;

    cout << "MaxHeap recorrido hacia adelante:\n\t[";
    maxHeap.call(PrintNode<typename IntMaxHeap::Node>, cout);
    cout << "]" << endl;

    // Pruebas de ApplyFunction
    cout << "-- PRUEBAS DE APPLY FUNCTION --\n";

    minHeap.ApplyFunction(AddOne);
    cout << "MinHeap tras usar AddOne:\n\t" << minHeap << endl;

    maxHeap.ApplyFunction(AddX<TX>, TX(10));
    cout << "MaxHeap tras usar AddX(10):\n\t" << maxHeap << endl;

    cout << "-- PRUEBAS DE POP_BACK --\n";

    cout << "Extrayendo elementos del MinHeap:\n";
    while (!minHeap.empty()) {
        auto node = minHeap.pop();
        cout << "\tExtraido: " << node
             << " | Heap restante: " << minHeap << endl;
    }

    cout << "Extrayendo elementos del MaxHeap:\n";
    while (!maxHeap.empty()) {
        auto node = maxHeap.pop();
        cout << "\tExtraido: " << node
             << " | Heap restante: " << maxHeap << endl;
    }

    cout << "-- PRUEBA DE HEAP VACIO --\n";

    try {
        minHeap.pop();
    } catch (const std::out_of_range& e) {
        cout << "Excepcion esperada: " << e.what() << endl;
    }

    cout << "-- PRUEBAS DE REINSERCION --\n";

    minHeap.push(10, 2);
    minHeap.push(4, 1);
    minHeap.push(15, 3);

    cout << "MinHeap luego de reinsertar:\n\t" << minHeap << endl;

    cout << "-- PRUEBAS DE CLEAR --\n";

    minHeap.clear();
    cout << "MinHeap luego de clear:\n\t" << minHeap << endl;

    cout << "-- PRUEBAS DE LECTURA --\n";

    IntMinHeap loadedMinHeap;
    ifstream inMin("minheap.txt");
    inMin >> loadedMinHeap;
    inMin.close();

    cout << "MinHeap leido desde archivo:\n\t"
         << loadedMinHeap << endl;

    IntMaxHeap loadedMaxHeap;
    ifstream inMax("maxheap.txt");
    inMax >> loadedMaxHeap;
    inMax.close();

    cout << "MaxHeap leido desde archivo:\n\t"
         << loadedMaxHeap << endl;

    cout << "-- EXTRACCION DE HEAPS LEIDOS --\n";

    cout << "MinHeap:\n\t";
    while (!loadedMinHeap.empty())
        cout << loadedMinHeap.pop() << " ";
    cout << endl;

    cout << "MaxHeap:\n\t";
    while (!loadedMaxHeap.empty())
        cout << loadedMaxHeap.pop() << " ";
    cout << endl;
}

template <typename Tree>
void TestTreeLifecycle(Tree& tree, const string& treeName, const string& filename);

template <typename AscTree, typename DescTree>
void DemoSearchTree(
    const string& treeName,
    const string& ascFilename,
    const string& descFilename
) {
    ofstream(ascFilename, ios::trunc).close();
    ofstream(descFilename, ios::trunc).close();

    const vector<pair<typename AscTree::value_type, Ref>> elements = {
        {8, 18}, {3, 13}, {10, 20}, {1, 11},
        {6, 16}, {14, 24}, {4, 14}, {7, 17}, {13, 23}
    };

    // --------------------------------------------------
    // INSERTION
    // --------------------------------------------------

    cout << "-- PRUEBAS DE INSERT (" << treeName << " ASCENDING) --\n";

    AscTree ascTree;
    TestContainer(ascTree, elements, ascFilename);

    cout << "-- PRUEBAS DE INSERT (" << treeName << " DESCENDING) --\n";

    DescTree descTree;
    TestContainer(descTree, elements, descFilename);

    // --------------------------------------------------
    // TRAVERSALS
    // --------------------------------------------------

    cout << "-- PRUEBAS DE RECORRIDO (" << treeName << " ASCENDING) --\n";
    TestTraversal(ascTree);

    cout << "-- PRUEBAS DE RECORRIDO (" << treeName << " DESCENDING) --\n";
    TestTraversal(descTree);

    // --------------------------------------------------
    // ITERATORS
    // --------------------------------------------------

    cout << "-- PRUEBAS DE ITERADORES --\n";

    cout << "AscTree usando range-based for (preorder):\n\t[";
    for (auto&& node : ascTree)
        cout << node << " ";
    cout << "]" << endl;

    cout << "AscTree usando rbegin/rend (postorder right-first):\n\t[";
    for (auto it = ascTree.rbegin(); it != ascTree.rend(); ++it)
        cout << *it << " ";
    cout << "]" << endl;

    // --------------------------------------------------
    // REINSERTION
    // --------------------------------------------------

    cout << "-- PRUEBAS DE REINSERCION --\n";

    ascTree.push(5, 15);
    ascTree.push(2, 12);
    ascTree.push(12, 22);

    cout << "AscTree luego de 3 inserts:\n" << ascTree << endl;

    cout << "Preorder despues de insertar:\n\t[";
    ascTree.call(PrintNode<typename AscTree::Node>, cout);
    cout << "]" << endl;

    TestTreeLifecycle(ascTree, treeName, ascFilename);
}

// Copy/move constructor y clear + reinsercion. Sirve para cualquier arbol,
// incluido el MerkleTree. 'tree' queda con los elementos reinsertados.
template <typename Tree>
void TestTreeCopyAndClear(Tree& tree, const string& treeName) {

    // --------------------------------------------------
    // COPY CONSTRUCTOR
    // --------------------------------------------------

    cout << "-- PRUEBAS DE COPY CONSTRUCTOR --\n";

    Tree copiedTree(tree);

    cout << "Arbol original:\n" << tree << endl;
    cout << "Arbol copiado:\n" << copiedTree << endl;

    copiedTree.push(20, 30);

    cout << "Arbol copiado luego de insertar 20:\n"
         << copiedTree << endl;

    cout << "Arbol original (sin cambios):\n"
         << tree << endl;

    // --------------------------------------------------
    // MOVE CONSTRUCTOR
    // --------------------------------------------------

    cout << "-- PRUEBAS DE MOVE CONSTRUCTOR --\n";

    Tree movedTree(std::move(copiedTree));

    cout << "Arbol movido:\n" << movedTree << endl;

    // --------------------------------------------------
    // CLEAR AND REINSERTION
    // --------------------------------------------------

    cout << "-- PRUEBAS DE CLEAR --\n";

    tree.clear();

    cout << treeName << " luego de clear:\n" << tree << endl;

    tree.push(10, 2);
    tree.push(5, 1);
    tree.push(15, 3);

    cout << treeName << " luego de reinsertar:\n"
         << tree << endl;
}

template <typename Tree>
void TestEmptyTree() {
    cout << "-- PRUEBAS DE ARBOL VACIO --\n";

    Tree emptyTree;

    cout << "Arbol vacio:\n" << emptyTree << endl;

    cout << "begin() == end(): "
         << (emptyTree.begin() == emptyTree.end()) << endl;
}

// Pruebas comunes a los arboles que se pueden reconstruir desde archivo:
// copy/move, clear, lectura desde archivo y arbol vacio.
template <typename Tree>
void TestTreeLifecycle(Tree& tree, const string& treeName, const string& filename) {

    TestTreeCopyAndClear(tree, treeName);

    // --------------------------------------------------
    // FILE READING
    // --------------------------------------------------

    cout << "-- PRUEBAS DE LECTURA --\n";

    Tree loadedTree;

    ifstream in(filename);
    in >> loadedTree;
    in.close();

    cout << treeName << " leido desde archivo:\n"
         << loadedTree << endl;

    cout << "-- RECORRIDOS DEL ARBOL LEIDO --\n";
    TestTraversal(loadedTree);

    TestEmptyTree<Tree>();
}

void DemoBinarySearchTree() {
    using IntAscTree  = BinarySearchTree<BinaryTreeAscTraits<TX>>;
    using IntDescTree = BinarySearchTree<BinaryTreeDescTraits<TX>>;

    DemoSearchTree<IntAscTree, IntDescTree>(
        "BinarySearchTree",
        "bst_asc.txt",
        "bst_desc.txt"
    );
}

void DemoAVLTree() {
    using IntAscTree  = AVLTree<AVLTreeAscTraits<TX>>;
    using IntDescTree = AVLTree<AVLTreeDescTraits<TX>>;

    DemoSearchTree<IntAscTree, IntDescTree>(
        "AVLTree",
        "avltree_asc.txt",
        "avltree_desc.txt"
    );
}

void DemoBTree() {
    using IntAscTree  = BTree<BTreeAscTraits<TX>>;
    using IntDescTree = BTree<BTreeDescTraits<TX>>;

    const string treeName     = "BTree";
    const string ascFilename  = "btree_asc.txt";
    const string descFilename = "btree_desc.txt";

    ofstream(ascFilename, ios::trunc).close();
    ofstream(descFilename, ios::trunc).close();

    const vector<pair<TX, Ref>> elements = {
        {8, 18}, {3, 13}, {10, 20}, {1, 11},
        {6, 16}, {14, 24}, {4, 14}, {7, 17}, {13, 23}
    };

    cout << "-- PRUEBAS DE INSERT (" << treeName << " ASCENDING, orden 3) --\n";

    IntAscTree ascTree(3);
    TestContainer(ascTree, elements, ascFilename);

    cout << "-- PRUEBAS DE INSERT (" << treeName << " DESCENDING, orden 3) --\n";

    IntDescTree descTree(3);
    TestContainer(descTree, elements, descFilename);

    cout << "-- PRUEBAS DE ORDEN --\n";

    IntAscTree order5(5);
    InsertElements(order5, elements);
    cout << "Mismos elementos con orden 5 (paginas de hasta 4 claves):\n" << order5 << endl;

    IntAscTree order1(1);
    cout << "Orden 1 se ajusta a: " << order1.order() << endl;


    cout << "-- PRUEBAS DE RECORRIDO (" << treeName << " ASCENDING) --\n";
    TestForwardTraversal(ascTree);

    // En orden descendente el primer elemento es el maximo: ningun valor es
    // mayor, asi que FirstThat lanza (igual que maneja TestTraversal).
    cout << "-- PRUEBAS DE RECORRIDO (" << treeName << " DESCENDING) --\n";
    try {
        TestForwardTraversal(descTree);
    } catch (const std::exception& e) {
        cerr << "FirstThat: " << e.what() << endl;
    }

    cout << "-- PRUEBAS DE DUPLICADOS --\n";

    IntAscTree dupTree({{5, 1}, {3, 2}, {5, 3}, {7, 4}, {5, 5}, {3, 6}}, 3);

    cout << "Valores repetidos con distinto Ref (conservan el orden de llegada):\n\t";
    dupTree.write(cout);
    cout << endl << dupTree << endl;

    dupTree.remove(5, 3);
    cout << "Luego de remove(5, 3) (solo ese par):\n\t";
    dupTree.write(cout);
    cout << endl;

    cout << "-- PRUEBAS DE REMOVE --\n";

    IntAscTree removeTree(3);
    for (TX v = 1; v <= 9; ++v)
        removeTree.push(v, v);

    cout << "Arbol inicial:\n" << removeTree << endl;

    removeTree.remove(9, 9);
    cout << "remove(9, 9) - hoja con claves de sobra:\n" << removeTree << endl;

    removeTree.remove(4, 4);
    cout << "remove(4, 4) - clave de la raiz (predecesor, fusion y prestamo):\n" << removeTree << endl;

    removeTree.remove(1, 1);
    removeTree.remove(2, 2);
    cout << "remove(1, 1) y remove(2, 2) - fusiones:\n" << removeTree << endl;

    removeTree.remove(99, 1);
    removeTree.remove(5, 99);
    cout << "remove(99, 1) y remove(5, 99) - no existen, sin cambios:\n" << removeTree << endl;

    for (TX v : {3, 5, 6, 7, 8})
        removeTree.remove(v, v);
    cout << "Luego de remover todo, empty(): " << removeTree.empty() << endl;

    cout << "-- PRUEBAS DE REINSERCION --\n";

    ascTree.push(5, 15);
    ascTree.push(2, 12);
    ascTree.push(12, 22);

    cout << "AscTree luego de 3 inserts:\n" << ascTree << endl;

    TestTreeCopyAndClear(ascTree, treeName);

    cout << "-- PRUEBAS DE LECTURA --\n";

    IntAscTree loadedTree(4);

    ifstream in(ascFilename);
    in >> loadedTree;
    in.close();

    cout << treeName << " leido desde archivo (con orden 4):\n"
         << loadedTree << endl;

    cout << "-- RECORRIDOS DEL ARBOL LEIDO --\n";
    TestForwardTraversal(loadedTree);

    TestEmptyTree<IntAscTree>();
}
void DemoHashTable() {

    using AscTable  = HashTable<TX, Ref, HashTableAscTraits<TX, Ref>>;
    using DescTable = HashTable<TX, Ref, HashTableDescTraits<TX, Ref>>;

    const string ascFilename  = "hashtable_asc.txt";
    const string descFilename = "hashtable_desc.txt";

    ofstream(ascFilename, ios::trunc).close();
    ofstream(descFilename, ios::trunc).close();

    const vector<pair<TX, Ref>> elements = {
        {8, 18}, {3, 13}, {10, 20}, {1, 11},
        {6, 16}, {14, 24}, {4, 14}, {7, 17}, {13, 23}
    };


    cout << "-- PRUEBAS DE INSERT (HashTable ASCENDING) --\n";
    AscTable ascTable;
    TestContainer(ascTable, elements, ascFilename);

    cout << "-- PRUEBAS DE INSERT (HashTable DESCENDING) --\n";
    DescTable descTable;
    TestContainer(descTable, elements, descFilename);

    cout << "-- PRUEBAS DE RECORRIDO (HashTable ASCENDING) --\n";
    TestTraversal(ascTable);

    cout << "-- PRUEBAS DE RECORRIDO (HashTable DESCENDING) --\n";
    TestTraversal(descTable);

    cout << "Claves en orden (inOrder):\n\t[";
    for (auto&& node : ascTable.inOrder())
        cout << node << " ";
    cout << "]" << endl;

    cout << "-- PRUEBAS DE CLAVE DUPLICADA (actualiza, no duplica) --\n";
    ascTable.push(8, 99);
    cout << "push(8, 99):\n" << ascTable << endl;

    cout << "-- PRUEBAS DE contains / at / operator[] --\n";
    cout << "contains(6):  " << ascTable.contains(6)  << endl;
    cout << "contains(42): " << ascTable.contains(42) << endl;
    cout << "at(10):       " << ascTable.at(10)       << endl;

    try {
        ascTable.at(42);
    } catch (const out_of_range& e) {
        cout << "at(42):       excepcion -> " << e.what() << endl;
    }

    ascTable[6] += 10;
    cout << "ascTable[6] += 10 -> at(6) = " << ascTable.at(6) << endl;

    ascTable[42] = 52;   // clave nueva: operator[] la inserta
    cout << "ascTable[42] = 52:\n" << ascTable << endl;

    cout << "-- PRUEBAS DE REMOVE POR CLAVE --\n";
    ascTable.remove(3);    // nodo con dos hijos
    ascTable.remove(42);   // hoja
    ascTable.remove(99); // clave inexistente: no hace nada
    cout << "Luego de remove(3), remove(42), remove(99):\n" << ascTable << endl;
    cout << "contains(3): " << ascTable.contains(3) << endl;

    // --------------------------------------------------
    // COPY / MOVE / CLEAR / LECTURA / VACIO (reutiliza helper de arboles)
    // --------------------------------------------------

    TestTreeLifecycle(ascTable, "HashTable", ascFilename);
}

void DemoMerkleTree() {
    using Merkle = MerkleTree<TX>;
    using Node   = Merkle::Node;

    const string filename = "merkletree.txt";
    ofstream(filename, ios::trunc).close();

    // (dato, ref). 5 hojas: el nivel impar hace subir un nodo sin hermano.
    const vector<pair<TX, Ref>> elements = {
        {10, 0}, {20, 1}, {30, 2}, {40, 3}, {50, 4}
    };

    auto printRoot = [](const string& label, const Merkle& tree) {
        cout << label << tree.root() << endl;
    };

    // --------------------------------------------------
    // CONSTRUCCION (reutiliza TestContainer)
    // Internos: (hash,-1)   Hojas: (hash(dato),ref)
    // --------------------------------------------------

    cout << "-- PRUEBAS DE INSERT (MerkleTree, 5 hojas) --\n";
    Merkle tree;
    TestContainer(tree, elements, filename);
    printRoot("Raiz: ", tree);
    cout << "Hojas: " << tree.leafCount() << endl;

    // --------------------------------------------------
    // RECORRIDOS
    // --------------------------------------------------

    cout << "-- PRUEBAS DE RECORRIDO (MerkleTree) --\n";
    cout << "Preorder:\n\t[";
    tree.call(PrintNode<Node>, cout);
    cout << "]" << endl;

    cout << "Postorder (derecha primero):\n\t[";
    tree.rcall(PrintNode<Node>, cout);
    cout << "]" << endl;

    cout << "Solo hojas, en orden de indice:\n\t[";
    for (auto&& node : tree.inOrder())
        if (!node.hasLeft() && !node.hasRight())
            cout << node << " ";
    cout << "]" << endl;

    // --------------------------------------------------
    // PROPIEDADES DE LA RAIZ
    // --------------------------------------------------

    cout << "-- MISMOS DATOS => MISMA RAIZ --\n";
    Merkle same;
    InsertElements(same, elements);
    printRoot("Raiz original: ", tree);
    printRoot("Raiz copia:    ", same);
    cout << "Iguales: " << (tree.root() == same.root()) << endl;

    cout << "-- UN DATO ALTERADO (30 -> 31) => OTRA RAIZ --\n";
    Merkle altered{{10, 0}, {20, 1}, {31, 2}, {40, 3}, {50, 4}};
    printRoot("Raiz alterada: ", altered);
    cout << "Iguales: " << (tree.root() == altered.root()) << endl;

    cout << "-- MISMOS DATOS EN OTRO ORDEN => OTRA RAIZ --\n";
    Merkle reversed{{50, 4}, {40, 3}, {30, 2}, {20, 1}, {10, 0}};
    printRoot("Raiz invertida: ", reversed);
    cout << "Iguales: " << (tree.root() == reversed.root()) << endl;

    // --------------------------------------------------
    // PUSH / UPDATE / REMOVE (la Ref es el indice de la hoja)
    // --------------------------------------------------

    auto printChanges = [](const string& label, const Merkle::Changes& changes) {
        cout << label << " (" << changes.size() << " hojas):\n";
        for (size_t i = 0; i < changes.size(); ++i) {
            const MerkleLeafChange& c = changes[i].getValue();
            const char* kind = c.kind == MerkleChange::Added   ? "agregada"
                             : c.kind == MerkleChange::Removed ? "eliminada"
                             :                                   "modificada";
            cout << "\thoja " << c.index << ": " << kind
                 << "  " << c.before << " -> " << c.after << '\n';
        }
    };

    cout << "-- PRUEBAS DE PUSH (6 hojas: niveles pares) --\n";
    tree.push(60, 5);
    cout << tree << endl;
    printRoot("Raiz: ", tree);

    cout << "-- FOTOGRAFIA (copia del arbol) --\n";
    Merkle snapshot(tree);
    printRoot("Raiz fotografiada: ", snapshot);

    cout << "-- PRUEBAS DE UPDATE --\n";
    cout << "update(20 -> 25, hoja 1): " << tree.update(20, 1, 25) << endl;
    cout << "update(99 -> 1, hoja 0) con dato anterior incorrecto: "
         << tree.update(99, 0, 1) << endl;

    cout << "-- PRUEBAS DE REMOVE (deja una lapida) --\n";
    tree.remove(40, 3);
    cout << "Luego de remove(40, 3):\n" << tree << endl;
    cout << "Hoja 3 eliminada: " << tree.isRemoved(3)
         << " | hojas vivas: " << tree.leafCount()
         << " | posiciones: " << tree.slotCount() << endl;

    Merkle::Hash before = tree.root();
    tree.remove(99, 9);
    tree.remove(10, 4);
    cout << "remove(99, 9) y remove(10, 4) no coinciden, raiz sin cambios: "
         << (tree.root() == before) << endl;

    cout << "-- VERIFICACION POR HASH --\n";
    cout << "verify(25, 1): " << tree.verify(25, 1)
         << " | verify(20, 1): " << tree.verify(20, 1) << endl;

    cout << "-- CAMBIOS DESDE LA FOTOGRAFIA --\n";
    printChanges("Cambios", tree.changesSince(snapshot));

    cout << "-- PUSH REUTILIZA LA LAPIDA --\n";
    tree.push(70, 0);
    cout << "Luego de push(70):\n" << tree << endl;
    printChanges("Cambios", tree.changesSince(snapshot));

    cout << "-- PUSH AL FINAL (cambia la cantidad de posiciones) --\n";
    tree.push(80, 0);
    printChanges("Cambios", tree.changesSince(snapshot));

    cout << "-- SIN CAMBIOS --\n";
    Merkle again(tree);
    printChanges("Cambios", tree.changesSince(again));

    // --------------------------------------------------
    // COPY / MOVE / CLEAR / VACIO (reutiliza helpers de arboles)
    // No se usa TestTreeLifecycle: el archivo guarda hashes, no los datos,
    // asi que no se puede reconstruir el arbol leyendolo.
    // --------------------------------------------------

    TestTreeCopyAndClear(tree, "MerkleTree");
    printRoot("Raiz luego de reinsertar: ", tree);

    TestEmptyTree<Merkle>();
    printRoot("Raiz del arbol vacio: ", Merkle{});
}
