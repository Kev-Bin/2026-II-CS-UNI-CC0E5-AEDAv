#ifndef __FIXTURES_H__
#define __FIXTURES_H__

// Datos semilla (valor, ref) compartidos por las demos. Se definen una sola
// vez aqui para que todas las estructuras de una misma familia se prueben
// con los mismos datos.

#include "DemoUtils.h"

// Secuencias (Vector y listas)
inline const Vector<TX> kSequenceSeed = {{0, 10}, {1, 11}, {2, 12}, {3, 13}, {4, 14}};
inline const Vector<TX> kVectorExtra  = {{5, 15}, {6, 16}, {7, 17}, {8, 18}, {9, 19}};
inline const Vector<TX> kListSeed     = {{5, 15}, {1, 11}, {8, 18}, {3, 13}};
inline const Vector<TX> kListInserts  = {{4, 12}, {11, 20}, {7, 6}};

// Heaps
inline const Vector<TX> kHeapSeed = {{5, 15}, {1, 11}, {8, 18}, {3, 13}, {9, 19}, {2, 12}, {7, 17}};

// Arboles ordenados (BST, AVL, BTree, HashTable)
inline const Vector<TX> kTreeSeed = {
    {8, 18}, {3, 13}, {10, 20}, {1, 11},
    {6, 16}, {14, 24}, {4, 14}, {7, 17}, {13, 23}
};
inline const Vector<TX> kTreeExtra = {{5, 15}, {2, 12}, {12, 22}};

// Reinsercion tras clear() (todas las familias)
inline const Vector<TX> kRefill = {{10, 2}, {5, 1}, {15, 3}};

#endif // __FIXTURES_H__
