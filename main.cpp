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
