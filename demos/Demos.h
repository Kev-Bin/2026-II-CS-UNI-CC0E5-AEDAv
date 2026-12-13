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
void DemoBTree();               // DemoTrees.cpp
void DemoBStarTree();           // DemoTrees.cpp
void DemoBPlusTree();           // DemoTrees.cpp
void DemoRectangleTree();       // DemoRectangleTree.cpp
void DemoHashTable();           // DemoHashTable.cpp
void DemoMerkleTree();          // DemoMerkleTree.cpp
void DemoGraph();               // DemoGraph.cpp

#endif // __DEMOS_H__
