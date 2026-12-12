#include <iostream>
#include <string>
#include "demos/Demos.h"

using namespace std;

// Registro de demos: agregar una estructura nueva es agregar una fila aqui.
struct DemoEntry {
    const char* name;
    void (*run)();
};

const DemoEntry kDemos[] = {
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
    {"Graph",                    DemoGraph},
};

// Compilar asi: make
// Ejecutar asi: ./main            (todas las demos)
//               ./main BTree      (solo una demo, por nombre)
int main(int argc, char* argv[]) {
    bool ran = false;

    for (const DemoEntry& demo : kDemos) {
        if (argc > 1 && string(argv[1]) != demo.name)
            continue;

        cout << "========== " << demo.name << " ==========\n";
        demo.run();
        ran = true;
    }

    if (!ran) {
        cout << "Demo desconocida: " << argv[1] << "\nDisponibles:";
        for (const DemoEntry& demo : kDemos)
            cout << ' ' << demo.name;
        cout << endl;
        return 1;
    }

    return 0;
}
