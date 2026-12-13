#include "Demos.h"
#include "DemoUtils.h"
#include "RectangleTreeExamples.h"

namespace {

void MostrarRectangulo(const Rectangle& rect) {
    cout << "[(" << rect.xMin << ", " << rect.yMin << "), ("
         << rect.xMax << ", " << rect.yMax << ")]";
}

void MostrarPagina(const RectanglePage& page, Depth depth = 0) {
    const string sangria(depth * 2, ' ');
    Rectangle bounds;
    if (!page.bounds(bounds))
        return;

    cout << sangria << (page.isLeaf() ? "Hoja" : "Rama")
         << " (" << page.size() << " entradas), envolvente ";
    MostrarRectangulo(bounds);
    cout << '\n';
    for (EntryIndex i = 0; i < page.size(); ++i) {
        if (page.isLeaf()) {
            const auto& record = *page.recordAt(i);
            cout << sangria << "  Ref " << record.getRef() << ' ';
            MostrarRectangulo(record.getValue());
            cout << '\n';
        } else {
            MostrarPagina(*page.childAt(i), depth + 1);
        }
    }
}

void MostrarConsulta(const RectangleTree& tree, const Rectangle& region) {
    vector<RectangleTree::Node> results;
    cout << "Region ";
    MostrarRectangulo(region);
    if (!tree.search(region, results)) {
        cout << " invalida\n";
        return;
    }

    cout << " -> " << results.size() << " coincidencias";
    for (const auto& record : results)
        cout << " | Ref " << record.getRef();
    cout << '\n';
}

} // namespace

void DemoRectangleTree() {
    using namespace rectangle_tree_examples;

    RectangleTree tree(4);

    Section("INSERCION EN UNA PAGINA DE CAPACIDAD 4");
    for (Ref ref = 1; ref <= 4; ++ref)
        insert(tree, records[ref - 1]);
    MostrarPagina(*tree.root());

    Section("DIVISION DE LA RAIZ AL INSERTAR LA REF 5");
    insert(tree, records[4]);
    MostrarPagina(*tree.root());

    Section("BUSQUEDA EXACTA");
    cout << "Existe el par con Ref 3: " << (tree.contains(records[2].bounds, 3) ? "si" : "no") << '\n';
    cout << "Insercion del par repetido: " << (insert(tree, records[2]) ? "aceptada" : "rechazada") << '\n';

    Section("BUSQUEDA POR REGION");
    MostrarConsulta(tree, query);
    MostrarConsulta(tree, {2, 2, 2, 2});
    MostrarConsulta(tree, {5, 5, 6, 6});
    MostrarConsulta(tree, {6, 5, 5, 6});

    Section("BORRADO Y CONTRACCION DE LA RAIZ");
    cout << "Borrar Ref 4: " << (remove(tree, records[3]) ? "si" : "no") << '\n';
    if (const auto* root = tree.root())
        MostrarPagina(*root);
    cout << "Borrar Ref 4 otra vez: " << (remove(tree, records[3]) ? "si" : "no") << '\n';
    MostrarConsulta(tree, query);

    Section("VACIADO Y REINSERCION");
    for (const auto& record : records)
        remove(tree, record);
    cout << "Registros despues de vaciar: " << tree.size() << '\n';
    insert(tree, records[0]);
    if (const auto* root = tree.root())
        MostrarPagina(*root);
}
