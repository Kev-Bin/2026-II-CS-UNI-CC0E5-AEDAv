/**
 * @mainpage AEDA Containers
 *
 * Estructuras de datos genéricas y demostraciones en C++23 para CC0E5 (UNI).
 *
 * @section aeda_estructuras Árboles y grafos
 *
 * - @ref BTree, @ref BPlusTree y @ref BStarTree almacenan pares de valor y
 *   referencia. @ref BTreeSnapshot permite recorrer una copia por índices y
 *   @ref BTreeRebalanceTrace registra las reparaciones de una inserción o un borrado.
 * - @ref RectangleTree indexa rectángulos cerrados en dos dimensiones. Su consulta
 *   por región devuelve los registros que intersectan la región, incluidos los bordes.
 *   La @ref guia_rectangle_tree explica el recorrido completo con la demo del proyecto.
 * - @ref UndirectedGraph guarda un grafo no dirigido y ponderado. Consulta
 *   @ref GraphAlgorithms.h para componentes, ciclos, bipartición y Prim,
 *   y @ref AStar.h para caminos de costo mínimo.
 *
 * @section aeda_demos Demos de consola y visualizadores
 *
 * Usa `make` para compilar las demos y `make run` para abrir el selector.
 * También puedes pasar el nombre de una demo como argumento, por ejemplo
 * `./main RectangleTree` o `.\main.exe Graph` en Windows.
 *
 * Con VTK 9 disponible para CMake, compila los visualizadores con
 * `cmake -S . -B build-vtk` y `cmake --build build-vtk`.
 * `TreeVTK` muestra la búsqueda y el rebalanceo de árboles B, B+ y B*,
 * `RectangleTreeVTK` muestra la jerarquía de páginas y sus rectángulos,
 * y `GraphVTK` muestra los pasos de búsqueda de caminos en el grafo.
 * Los tres ejecutables admiten `--smoke-test`.
 * Consulta @ref TreeView, @ref RectangleTreeView y @ref GraphView para el renderizado.
 *
 * Genera este manual con `doxygen Doxyfile` y abre `docs/html/index.html`.
 */
/** @file main.cpp
 * @brief Selector de demostraciones de consola.
 */
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "demos/Demos.h"

using namespace std;

namespace {

// Registro de demos: agregar una estructura nueva es agregar una fila aqui.
struct DemoEntry {
    const char* name;
    void (*run)();
};

const vector<DemoEntry> kDemos = {
    {"Vector",                   DemoVector},
    {"RaceCondition",            DemoRaceCondition},
    {"LinkedList",               DemoLinkedList},
    {"CircularLinkedList",       DemoCircularLinkedList},
    {"DoublyLinkedList",         DemoDoublyLinkedList},
    {"CircularDoublyLinkedList", DemoCircularDoublyLinkedList},
    {"Heap",                     DemoHeap},
    {"BinarySearchTree",         DemoBinarySearchTree},
    {"AVLTree",                  DemoAVLTree},
    {"HashTable",                DemoHashTable},
    {"MerkleTree",               DemoMerkleTree},
    {"BTree",                    DemoBTree},
    {"BStarTree",                DemoBStarTree},
    {"BPlusTree",                DemoBPlusTree},
    {"RectangleTree",            DemoRectangleTree},
    {"Graph",                    DemoGraph},
};

void RunDemo(const DemoEntry& demo) {
    cout << "\n========== " << demo.name << " ==========\n";
    demo.run();
}

int RunDemoByName(const string& name) {
    for (const DemoEntry& demo : kDemos) {
        if (name == demo.name) {
            RunDemo(demo);
            return 0;
        }
    }

    cerr << "Demo desconocida: " << name << "\nDisponibles:";
    for (const DemoEntry& demo : kDemos)
        cerr << ' ' << demo.name;
    cerr << '\n';
    return 1;
}

void ShowMenu() {
    cout << "\nDemos disponibles\n";
    for (size_t i = 0; i < kDemos.size(); ++i)
        cout << i + 1 << ". " << kDemos[i].name << '\n';
    cout << "0. Salir\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc > 1)
        return RunDemoByName(argv[1]);

    ShowMenu();
    string line;
    while (cout << "Elige una demo: " && getline(cin, line)) {
        istringstream input(line);
        size_t choice;
        char extra;
        if (!(input >> choice) || (input >> extra) || choice > kDemos.size()) {
            cout << "Ingresa un numero entre 0 y " << kDemos.size() << ".\n";
            continue;
        }
        if (choice == 0)
            break;

        RunDemo(kDemos[choice - 1]);
        cout << "\nPulsa Enter para volver al menu...";
        if (!getline(cin, line))
            break;
        ShowMenu();
    }

    return 0;
}
