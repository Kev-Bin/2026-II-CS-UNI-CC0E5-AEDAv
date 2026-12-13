// Demos de arboles de busqueda: BinarySearchTree, AVLTree, BTree, BStarTree y
// BPlusTree. Todos usan OrderedSuite; los arboles B agregan pruebas propias
// como extras.

#include <atomic>
#include <thread>
#include "Demos.h"
#include "Suites.h"
#include "../containers/containers/Trees/Binary Trees/BinarySearchTree.h"
#include "../containers/containers/Trees/Binary Trees/AVLTree.h"
#include "../containers/containers/Trees/BTree/BTree.h"
#include "../containers/containers/Trees/BTree/BStarTree/BStarTree.h"
#include "../containers/containers/Trees/BTree/BPlusTree/BPlusTree.h"

void DemoBinarySearchTree() {
    OrderedSuite<BinarySearchTree<BinaryTreeAscTraits<TX>>,
                 BinarySearchTree<BinaryTreeDescTraits<TX>>>("BinarySearchTree", "bst");
}

void DemoAVLTree() {
    OrderedSuite<AVLTree<AVLTreeAscTraits<TX>>,
                 AVLTree<AVLTreeDescTraits<TX>>>("AVLTree", "avltree");
}

// --------------------------------------------------------------------------
// BTree
// --------------------------------------------------------------------------

namespace {

using BTreeAsc  = BTree<BTreeAscTraits<TX>>;
using BTreeDesc = BTree<BTreeDescTraits<TX>>;

// El mismo contenido con otros ordenes: orden 5, orden invalido y lectura
// del archivo ascendente sobre un arbol de orden 4.
void TestBTreeOrder() {
    Section("PRUEBAS DE ORDEN");

    BTreeAsc order5(5);
    InsertElements(order5, kTreeSeed);
    Show("Mismos elementos con orden 5 (paginas de hasta 4 claves)", order5);

    BTreeAsc order1(1);
    cout << "Orden 1 se ajusta a: " << order1.order() << endl;

    BTreeAsc order4(4);
    LoadInto("btree_asc.txt", order4);
    Show("btree_asc.txt leido sobre un arbol de orden 4", order4);
}

void TestBTreeDuplicates() {
    Section("PRUEBAS DE DUPLICADOS");

    BTreeAsc dupTree({{5, 1}, {3, 2}, {5, 3}, {7, 4}, {5, 5}, {3, 6}}, 3);

    cout << "Valores repetidos con distinto Ref (conservan el orden de llegada):\n\t";
    dupTree.write(cout);
    cout << endl << dupTree << endl;

    dupTree.remove(5, 3);
    cout << "Luego de remove(5, 3) (solo ese par):\n\t";
    dupTree.write(cout);
    cout << endl;
}

void TestBTreeRemove() {
    Section("PRUEBAS DE REMOVE");

    BTreeAsc tree(3);
    for (TX v = 1; v <= 9; ++v)
        tree.push(v, v);
    Show("Arbol inicial", tree);

    tree.remove(9, 9);
    Show("remove(9, 9) - hoja con claves de sobra", tree);

    tree.remove(4, 4);
    Show("remove(4, 4) - clave de la raiz (predecesor, fusion y prestamo)", tree);

    tree.remove(1, 1);
    tree.remove(2, 2);
    Show("remove(1, 1) y remove(2, 2) - fusiones", tree);

    tree.remove(99, 1);
    tree.remove(5, 99);
    Show("remove(99, 1) y remove(5, 99) - no existen, sin cambios", tree);

    for (TX v : {3, 5, 6, 7, 8})
        tree.remove(v, v);
    cout << "Luego de remover todo, empty(): " << tree.empty() << endl;
}

} // namespace

void DemoBTree() {
    OrderedSuite<BTreeAsc, BTreeDesc>(
        "BTree", "btree",
        [] { return BTreeAsc(3); },
        [] { return BTreeDesc(3); },
        [](BTreeAsc&) {
            TestBTreeOrder();
            TestBTreeDuplicates();
            TestBTreeRemove();
        });
}

// --------------------------------------------------------------------------
// B*Tree
// --------------------------------------------------------------------------

namespace {

using BStarAsc  = BStarTree<BStarTreeAscTraits<TX>>;
using BStarDesc = BStarTree<BStarTreeDescTraits<TX>>;

// Orden 4: hasta 3 claves por pagina, minimo 2 (2/3), raiz hasta 4.
void TestBStarParams() {
    Section("PARAMETROS DEL B*TREE");

    for (Order order : {3, 4, 7, 10}) {
        BStarAsc tree(order);
        cout << "Orden " << order << ": max " << tree.maxKeys()
             << ", min " << tree.minKeys() << ", raiz max " << 2 * tree.minKeys() << endl;
    }
}

// Inserciones crecientes: split de la raiz (1 -> 2), prestamos a un vecino
// con espacio (2 -> 2) y, cuando los vecinos estan llenos, split 2 -> 3.
void TestBStarInsert() {
    Section("PRUEBAS DE INSERT PASO A PASO (orden 4)");

    BStarAsc tree(4);
    for (TX v = 1; v <= 12; ++v) {
        tree.push(v, v);
        Show("push(" + to_string(v) + ")", tree);
    }
}

// Borrados: prestamo de un vecino con claves de sobra, fusion 3 -> 2 y
// fusion 2 -> 1 bajo la raiz (el arbol pierde un nivel).
void TestBStarRemove() {
    Section("PRUEBAS DE REMOVE PASO A PASO (orden 4)");

    BStarAsc tree(4);
    for (TX v = 1; v <= 12; ++v)
        tree.push(v, v);
    Show("Arbol inicial", tree);

    for (TX v : {12, 11, 1, 6, 2, 9}) {
        tree.remove(v, v);
        Show("remove(" + to_string(v) + ", " + to_string(v) + ")", tree);
    }

    tree.remove(99, 1);
    tree.remove(5, 99);
    Show("remove(99, 1) y remove(5, 99) - no existen, sin cambios", tree);

    for (TX v : {3, 4, 5, 7, 8, 10})
        tree.remove(v, v);
    cout << "Luego de remover todo, empty(): " << tree.empty() << endl;
}

void TestBStarDuplicates() {
    Section("PRUEBAS DE DUPLICADOS");

    BStarAsc dupTree({{5, 1}, {3, 2}, {5, 3}, {7, 4}, {5, 5}, {3, 6}, {5, 7}}, 4);

    cout << "Valores repetidos con distinto Ref (conservan el orden de llegada):\n\t";
    dupTree.write(cout);
    cout << endl << dupTree << endl;

    dupTree.remove(5, 3);
    cout << "Luego de remove(5, 3) (solo ese par):\n\t";
    dupTree.write(cout);
    cout << endl;
}

} // namespace

void DemoBStarTree() {
    OrderedSuite<BStarAsc, BStarDesc>(
        "BStarTree", "bstartree",
        [] { return BStarAsc(4); },
        [] { return BStarDesc(4); },
        [](BStarAsc&) {
            TestBStarParams();
            TestBStarInsert();
            TestBStarRemove();
            TestBStarDuplicates();
        });
}

// --------------------------------------------------------------------------
// B+Tree
// --------------------------------------------------------------------------

namespace {

using BPlusAsc  = BPlusTree<BPlusTreeAscTraits<TX>>;
using BPlusDesc = BPlusTree<BPlusTreeDescTraits<TX>>;

// Inserciones crecientes con orden 3 (hasta 2 claves por pagina): al partir
// una hoja su primera clave derecha se COPIA al padre (queda en la hoja); al
// partir una pagina interna la clave del medio SUBE (sale de la pagina).
void TestBPlusInsert() {
    Section("PRUEBAS DE INSERT PASO A PASO (orden 3)");

    BPlusAsc tree(3);
    for (TX v = 1; v <= 8; ++v) {
        tree.push(v, v);
        Show("push(" + to_string(v) + ")", tree);
    }

    cout << "Las hojas enlazadas contienen todos los valores (write recorre la cadena next):\n\t";
    tree.write(cout);
    cout << endl;
}

// Borrados: prestamo entre hojas (el separador pasa a ser la nueva primera
// clave de la hoja derecha), separador viejo (se borra la menor clave de una
// hoja y el padre conserva ese valor como enrutador), fusion de hojas y
// colapso de la raiz.
void TestBPlusRemove() {
    Section("PRUEBAS DE REMOVE PASO A PASO (orden 3)");

    BPlusAsc tree(3);
    for (TX v = 1; v <= 8; ++v)
        tree.push(v, v);
    Show("Arbol inicial", tree);

    tree.remove(5, 5);
    Show("remove(5, 5) - el 5 sigue como separador, pero ya no esta en las hojas", tree);
    cout << "Valores reales:\n\t";
    tree.write(cout);
    cout << endl;

    for (TX v : {8, 1, 2, 6}) {
        tree.remove(v, v);
        Show("remove(" + to_string(v) + ", " + to_string(v) + ")", tree);
    }

    tree.remove(99, 1);
    tree.remove(3, 99);
    Show("remove(99, 1) y remove(3, 99) - no existen, sin cambios", tree);

    for (TX v : {3, 4, 7})
        tree.remove(v, v);
    cout << "Luego de remover todo, empty(): " << tree.empty() << endl;
}

void TestBPlusDuplicates() {
    Section("PRUEBAS DE DUPLICADOS");

    BPlusAsc dupTree({{5, 1}, {3, 2}, {5, 3}, {7, 4}, {5, 5}, {3, 6}, {5, 7}}, 3);

    cout << "Valores repetidos con distinto Ref (conservan el orden de llegada):\n\t";
    dupTree.write(cout);
    cout << endl << dupTree << endl;

    dupTree.remove(5, 3);
    cout << "Luego de remove(5, 3) (solo ese par):\n\t";
    dupTree.write(cout);
    cout << endl;
}

// Recorre la cadena de hojas: cantidad, suma, suma de los valores menores a
// 'below' y si sale ordenado.
struct LeafScan {
    RecordCount count   = 0;
    KeySum sum     = 0;
    KeySum baseSum = 0;
    bool      ordered = true;
};

LeafScan ScanLeaves(BPlusAsc& tree, TX below = 0) {
    LeafScan scan;
    bool first = true;
    TX prev = 0;

    for (auto it = tree.begin(); it != tree.end(); ++it) {
        TX v = (*it).getValue();
        if (!first && v < prev)
            scan.ordered = false;
        prev  = v;
        first = false;
        ++scan.count;
        scan.sum += v;
        if (v < below)
            scan.baseSum += v;
    }
    return scan;
}

void ReportScan(const string& label, const LeafScan& scan, RecordCount count, KeySum sum) {
    bool ok = scan.ordered && scan.count == count && scan.sum == sum;
    cout << label << ": " << scan.count << " de " << count << " elementos, suma "
         << scan.sum << " de " << sum << ", ordenado: " << scan.ordered
         << (ok ? "  -> OK" : "  -> *** INCONSISTENTE ***") << endl;
}

// Fase 1: varios hilos insertan en paralelo sobre el mismo arbol.
// Fase 2: varios hilos borran los pares en paralelo.
// Fase 3: insercion/borrado continuo mientras otro hilo copia el arbol.
void TestBPlusConcurrency() {
    Section("PRUEBAS DE CONCURRENCIA");

    const TX  N        = 4000;
    const WorkerCount NThreads = 4;
    BPlusAsc  tree(4);

    auto runWorkers = [&](auto work) {
        thread workers[NThreads];
        for (WorkerId t = 0; t < NThreads; ++t)
            workers[t] = thread(work, t);
        for (auto& worker : workers)
            worker.join();
    };

    runWorkers([&](WorkerId t) {
        for (TX v = t; v < N; v += NThreads)
            tree.push(v, v);
    });

    KeySum allSum = 0, oddSum = 0;
    for (TX v = 0; v < N; ++v) {
        allSum += v;
        if (v % 2) oddSum += v;
    }
    ReportScan(to_string(NThreads) + " hilos haciendo push", ScanLeaves(tree), N, allSum);

    runWorkers([&](WorkerId t) {
        for (TX v = t; v < N; v += NThreads)
            if (v % 2 == 0)
                tree.remove(v, v);
    });
    ReportScan(to_string(NThreads) + " hilos haciendo remove de los pares", ScanLeaves(tree), N / 2, oddSum);

    // Los hilos insertan y borran sin parar valores propios (>= N) mientras
    // otro hilo copia el arbol. Los impares < N nunca cambian, asi que cada
    // copia debe salir ordenada, con todos ellos y con un tamano entre N/2 y
    // N/2 + NThreads * Batch. Sin bloquear el origen al copiar, la copia lee
    // paginas a medio partir o fusionar y esto falla (o el programa se cae).
    const TX     Batch  = 50;
    const CopyCount Copies = 500;
    atomic<bool> done{false};
    CopyCount badCopies = 0;

    thread copier([&] {
        for (CopyCount c = 0; c < Copies; ++c) {
            BPlusAsc snapshot(tree);
            LeafScan scan = ScanLeaves(snapshot, N);
            if (!scan.ordered || scan.baseSum != oddSum ||
                scan.count < static_cast<RecordCount>(N / 2) || scan.count > static_cast<RecordCount>(N / 2 + NThreads * Batch))
                ++badCopies;
        }
        done = true;
    });

    runWorkers([&](WorkerId t) {
        while (!done) {
            for (TX j = 0; j < Batch; ++j)
                tree.push(N + t + NThreads * j, j);
            for (TX j = 0; j < Batch; ++j)
                tree.remove(N + t + NThreads * j, j);
        }
    });
    copier.join();

    ReportScan("Luego de push/remove en paralelo con copias", ScanLeaves(tree), N / 2, oddSum);
    cout << "Copias tomadas mientras otros hilos modificaban: " << Copies
         << ", inconsistentes: " << badCopies
         << (badCopies == 0 ? "  -> OK" : "  -> *** RACE CONDITION ***") << endl;
}

} // namespace

void DemoBPlusTree() {
    OrderedSuite<BPlusAsc, BPlusDesc>(
        "BPlusTree", "bplustree",
        [] { return BPlusAsc(3); },
        [] { return BPlusDesc(3); },
        [](BPlusAsc&) {
            TestBPlusInsert();
            TestBPlusRemove();
            TestBPlusDuplicates();
            TestBPlusConcurrency();
        });
}
