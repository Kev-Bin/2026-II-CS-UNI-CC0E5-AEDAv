// Demo de MerkleTree. No usa OrderedSuite: no es un arbol de busqueda y su
// archivo guarda hashes (no los datos), asi que no se puede reconstruir
// leyendolo. Reutiliza los tests de capacidad que si le aplican.

#include "Demos.h"
#include "Suites.h"
#include "../containers/containers/Trees/MerkleTree.h"

namespace {

using Merkle = MerkleTree<TX>;

void PrintRoot(const string& label, const Merkle& tree) {
    cout << label << tree.root() << endl;
}

void PrintChanges(const string& label, const Merkle::Changes& changes) {
    cout << label << " (" << changes.size() << " hojas):\n";
    for (size_t i = 0; i < changes.size(); ++i) {
        const MerkleLeafChange& c = changes[i].getValue();
        const char* kind = c.kind == MerkleChange::Added   ? "agregada"
                         : c.kind == MerkleChange::Removed ? "eliminada"
                         :                                   "modificada";
        cout << "\thoja " << c.index << ": " << kind
             << "  " << c.before << " -> " << c.after << '\n';
    }
}

} // namespace

void DemoMerkleTree() {
    const string filename = "merkletree.txt";
    ResetFile(filename);

    // (dato, ref). 5 hojas: el nivel impar hace subir un nodo sin hermano.
    const Elements<Merkle> elements = {{10, 0}, {20, 1}, {30, 2}, {40, 3}, {50, 4}};

    // Internos: (hash,-1)   Hojas: (hash(dato),ref)
    Section("PRUEBAS DE INSERT (MerkleTree, 5 hojas)");
    Merkle tree;
    TestPushAndPersist(tree, elements, filename);
    PrintRoot("Raiz: ", tree);
    cout << "Hojas: " << tree.leafCount() << endl;

    Section("PRUEBAS DE RECORRIDO (MerkleTree)");
    PrintForward("Preorder", tree);
    PrintBackward("Postorder (derecha primero)", tree);

    cout << "Solo hojas, en orden de indice:\n\t[";
    for (auto&& node : tree.inOrder())
        if (!node.hasLeft() && !node.hasRight())
            cout << node << " ";
    cout << "]" << endl;

    // --------------------------------------------------
    // PROPIEDADES DE LA RAIZ
    // --------------------------------------------------

    Section("MISMOS DATOS => MISMA RAIZ");
    Merkle same;
    InsertElements(same, elements);
    PrintRoot("Raiz original: ", tree);
    PrintRoot("Raiz copia:    ", same);
    cout << "Iguales: " << (tree.root() == same.root()) << endl;

    Section("UN DATO ALTERADO (30 -> 31) => OTRA RAIZ");
    Merkle altered{{10, 0}, {20, 1}, {31, 2}, {40, 3}, {50, 4}};
    PrintRoot("Raiz alterada: ", altered);
    cout << "Iguales: " << (tree.root() == altered.root()) << endl;

    Section("MISMOS DATOS EN OTRO ORDEN => OTRA RAIZ");
    Merkle reversed{{50, 4}, {40, 3}, {30, 2}, {20, 1}, {10, 0}};
    PrintRoot("Raiz invertida: ", reversed);
    cout << "Iguales: " << (tree.root() == reversed.root()) << endl;

    // --------------------------------------------------
    // PUSH / UPDATE / REMOVE (la Ref es el indice de la hoja)
    // --------------------------------------------------

    Section("PRUEBAS DE PUSH (6 hojas: niveles pares)");
    tree.push(60, 5);
    cout << tree << endl;
    PrintRoot("Raiz: ", tree);

    Section("FOTOGRAFIA (copia del arbol)");
    Merkle snapshot(tree);
    PrintRoot("Raiz fotografiada: ", snapshot);

    Section("PRUEBAS DE UPDATE");
    cout << "update(20 -> 25, hoja 1): " << tree.update(20, 1, 25) << endl;
    cout << "update(99 -> 1, hoja 0) con dato anterior incorrecto: "
         << tree.update(99, 0, 1) << endl;

    Section("PRUEBAS DE REMOVE (deja una lapida)");
    tree.remove(40, 3);
    Show("Luego de remove(40, 3)", tree);
    cout << "Hoja 3 eliminada: " << tree.isRemoved(3)
         << " | hojas vivas: " << tree.leafCount()
         << " | posiciones: " << tree.slotCount() << endl;

    Merkle::Hash before = tree.root();
    tree.remove(99, 9);
    tree.remove(10, 4);
    cout << "remove(99, 9) y remove(10, 4) no coinciden, raiz sin cambios: "
         << (tree.root() == before) << endl;

    Section("VERIFICACION POR HASH");
    cout << "verify(25, 1): " << tree.verify(25, 1)
         << " | verify(20, 1): " << tree.verify(20, 1) << endl;

    Section("CAMBIOS DESDE LA FOTOGRAFIA");
    PrintChanges("Cambios", tree.changesSince(snapshot));

    Section("PUSH REUTILIZA LA LAPIDA");
    tree.push(70, 0);
    Show("Luego de push(70)", tree);
    PrintChanges("Cambios", tree.changesSince(snapshot));

    Section("PUSH AL FINAL (cambia la cantidad de posiciones)");
    tree.push(80, 0);
    PrintChanges("Cambios", tree.changesSince(snapshot));

    Section("SIN CAMBIOS");
    Merkle again(tree);
    PrintChanges("Cambios", tree.changesSince(again));

    // --------------------------------------------------
    // COPY / MOVE / CLEAR / VACIO
    // --------------------------------------------------

    TestCopyMove(tree, "MerkleTree");

    Section("PRUEBAS DE CLEAR Y REINSERCION");
    TestClearRefill(tree, "MerkleTree");
    PrintRoot("Raiz luego de reinsertar: ", tree);

    Merkle empty;
    TestEmpty(empty);
    PrintRoot("Raiz del arbol vacio: ", empty);
}
