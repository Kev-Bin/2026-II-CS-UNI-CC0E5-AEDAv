// Demos de arboles de busqueda: BinarySearchTree, AVLTree y BTree. Los tres
// usan OrderedSuite; el BTree agrega sus pruebas propias como extras.

#include "Demos.h"
#include "Suites.h"
#include "../containers/containers/Trees/Binary Trees/BinarySearchTree.h"
#include "../containers/containers/Trees/Binary Trees/AVLTree.h"
#include "../containers/containers/Trees/BTree/BTree.h"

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
