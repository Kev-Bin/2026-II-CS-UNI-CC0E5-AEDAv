// Demo de HashTable: OrderedSuite mas las pruebas propias de un diccionario
// (clave duplicada, contains/find/operator[], remove por clave).

#include "Demos.h"
#include "Suites.h"
#include "../containers/containers/Trees/HashTable.h"

namespace {

using AscTable  = HashTable<TX, HashTableAscTraits<TX>>;
using DescTable = HashTable<TX, HashTableDescTraits<TX>>;

void TestHashTableDictionary(AscTable& table) {
    PrintIterated("Claves en orden (inOrder)", table.inOrder());

    Section("PRUEBAS DE CLAVE DUPLICADA (actualiza, no duplica)");
    table.push(8, 99);
    Show("push(8, 99)", table);

    Section("PRUEBAS DE contains / find / operator[]");
    cout << "contains(6):  " << table.contains(6)  << endl;
    cout << "contains(42): " << table.contains(42) << endl;
    cout << "*find(10):    " << *table.find(10)    << endl;
    cout << "find(42):     " << (table.find(42) ? "encontrada" : "nullptr") << endl;

    table[6] += 10;
    cout << "table[6] += 10 -> *find(6) = " << *table.find(6) << endl;

    table[42] = 52;   // clave nueva: operator[] la inserta
    Show("table[42] = 52", table);

    Section("PRUEBAS DE REMOVE POR CLAVE");
    table.remove(3);    // nodo con dos hijos
    table.remove(42);   // hoja
    table.remove(99);   // clave inexistente: no hace nada
    Show("Luego de remove(3), remove(42), remove(99)", table);
    cout << "contains(3): " << table.contains(3) << endl;
}

} // namespace

void DemoHashTable() {
    OrderedSuite<AscTable, DescTable>(
        "HashTable", "hashtable",
        DefaultMake<AscTable>{}, DefaultMake<DescTable>{},
        TestHashTableDictionary);
}
