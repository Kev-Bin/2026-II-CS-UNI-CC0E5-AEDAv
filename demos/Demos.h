#ifndef __DEMOS_H__
#define __DEMOS_H__

// Capa 3 de las demos: una funcion por estructura. Cada una solo elige tipos,
// archivos y pruebas propias; el guion comun vive en Suites.h.

#include "../types.h"

void DemoVector();              // DemoSequences.cpp
void DemoRaceCondition();       // DemoSequences.cpp
void DemoLinkedList();          // DemoSequences.cpp
void DemoCircularLinkedList();  // DemoSequences.cpp
void DemoDoublyLinkedList();    // DemoSequences.cpp
void DemoCircularDoublyLinkedList(); // DemoSequences.cpp
void DemoHeap();                // DemoHeap.cpp
void DemoBinarySearchTree();    // DemoTrees.cpp
void DemoAVLTree();             // DemoTrees.cpp
/// @brief Ejecuta las demostraciones del árbol B y sus recorridos.
void DemoBTree();               // DemoTrees.cpp
/// @brief Ejecuta las demostraciones de inserción y borrado del árbol B*.
void DemoBStarTree();           // DemoTrees.cpp
/// @brief Ejecuta las demostraciones del árbol B+ y sus hojas enlazadas.
void DemoBPlusTree();           // DemoTrees.cpp
/// @brief Muestra el R-tree, sus consultas espaciales y los cambios de altura.
void DemoRectangleTree();       // DemoRectangleTree.cpp
void DemoHashTable();           // DemoHashTable.cpp
void DemoMerkleTree();          // DemoMerkleTree.cpp
/// @brief Muestra recorridos, caminos mínimos y expansión mínima en un grafo ponderado.
void DemoGraph();               // DemoGraph.cpp

#endif // __DEMOS_H__
