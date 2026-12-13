/**
 * @file GraphAlgorithms.h
 * @brief Algoritmos sobre grafos no dirigidos: componentes, ciclos, bipartito y árbol de expansión mínima (Prim).
 *
 * Son funciones libres: no modifican la clase grafo y solo usan su API de
 * lectura (readLock, vertexCount, vertexAt, indexOf, neighbors). Sirven para
 * cualquier tipo G con esa interfaz (hoy UndirectedGraph).
 *
 * Cada función toma readLock() durante todo el cálculo, así que no se debe
 * llamar con el lock ya tomado por el mismo hilo.
 */
#ifndef __GRAPH_ALGORITHMS_H__
#define __GRAPH_ALGORITHMS_H__

#include "UndirectedGraph.h"
#include "../Heap.h"

namespace graph_detail {

/// @brief Vector de @p n elementos con el mismo valor inicial.
template <typename V>
Vector<V> filled(size_t n, const V& value) {
    Vector<V> v;
    for (size_t i = 0; i < n; ++i)
        v.pushBack(value, 0);
    return v;
}

/**
 * @brief Pinta con @p label todos los vértices alcanzables desde @p start (BFS por posiciones).
 * @tparam G Grafo con la interfaz de lectura de UndirectedGraph.
 * @param g Grafo que se recorre con el bloqueo de lectura ya adquirido.
 * @param start Posición del vértice inicial.
 * @param label Etiqueta que se asigna a la componente.
 * @param[in,out] comp Etiqueta de componente por posición. El valor -1 indica que falta visitar el vértice.
 */
template <typename G>
void labelComponent(const G& g, size_t start, long long label, Vector<long long>& comp) {
    Vector<size_t> queue;
    queue.pushBack(start, 0);
    comp[start].setValue(label);

    for (size_t head = 0; head < queue.size(); ++head) {
        const auto* node = g.vertexAt(queue[head].getValue());
        const auto& adj  = node->getValue().adjacency();

        for (size_t i = 0; i < adj.size(); ++i) {
            const size_t nb = g.indexOf(adj[i].getRef());
            if (comp[nb].getValue() < 0) {
                comp[nb].setValue(label);
                queue.pushBack(nb, 0);
            }
        }
    }
}

/// @brief Número de componentes conexas, sin tomar el lock.
template <typename G>
size_t countComponents(const G& g) {
    const size_t n = g.vertexCount();
    Vector<long long> comp = filled<long long>(n, -1);

    size_t count = 0;
    for (size_t i = 0; i < n; ++i)
        if (comp[i].getValue() < 0)
            labelComponent(g, i, static_cast<long long>(count++), comp);
    return count;
}

} // namespace graph_detail

/// @brief Número de componentes conexas (un grafo vacío tiene 0).
template <typename G>
size_t connectedComponents(const G& g) {
    auto lock = g.readLock();
    return graph_detail::countComponents(g);
}

/// @brief true si todos los vértices están conectados (el grafo vacío se considera conexo).
template <typename G>
bool isConnected(const G& g) {
    auto lock = g.readLock();
    return graph_detail::countComponents(g) <= 1;
}

/**
 * @brief true si el grafo tiene algún ciclo.
 *
 * En un grafo simple (sin bucles ni aristas repetidas, como UndirectedGraph)
 * un bosque cumple E = V - C, donde C es el número de componentes. Cualquier
 * arista extra cierra un ciclo, así que basta con comparar E con V - C.
 */
template <typename G>
bool hasCycle(const G& g) {
    auto lock = g.readLock();
    const size_t c = graph_detail::countComponents(g);
    return g.edgeCount() > g.vertexCount() - c;
}

/**
 * @brief true si los vértices se pueden pintar con 2 colores sin que una arista una dos del mismo color.
 *
 * BFS por cada componente alternando el color; falla al encontrar una arista
 * entre vértices del mismo color (eso indica un ciclo de longitud impar).
 */
template <typename G>
bool isBipartite(const G& g) {
    auto lock = g.readLock();

    const size_t n = g.vertexCount();
    Vector<int> color = graph_detail::filled<int>(n, -1);

    for (size_t s = 0; s < n; ++s) {
        if (color[s].getValue() >= 0)
            continue;

        Vector<size_t> queue;
        queue.pushBack(s, 0);
        color[s].setValue(0);

        for (size_t head = 0; head < queue.size(); ++head) {
            const size_t idx = queue[head].getValue();
            const auto&  adj = g.vertexAt(idx)->getValue().adjacency();

            for (size_t i = 0; i < adj.size(); ++i) {
                const size_t nb = g.indexOf(adj[i].getRef());
                if (color[nb].getValue() < 0) {
                    color[nb].setValue(1 - color[idx].getValue());
                    queue.pushBack(nb, 0);
                } else if (color[nb].getValue() == color[idx].getValue()) {
                    return false;
                }
            }
        }
    }
    return true;
}

/**
 * @brief Árbol de expansión mínima con Prim (bosque si el grafo no es conexo).
 *
 * Usa MinHeap<W> con inserción perezosa: el heap no tiene "decrease-key", así
 * que al mejorar la clave de un vértice se vuelve a insertar y las entradas
 * viejas se descartan cuando salen (el vértice ya está en el árbol).
 *
 * @return Grafo nuevo con los mismos vértices y solo las aristas del árbol.
 */
template <typename G>
G primMST(const G& g) {
    using W = typename G::weight_type;

    G mst;
    auto lock = g.readLock();

    const size_t n = g.vertexCount();
    for (size_t i = 0; i < n; ++i) {
        const auto* node = g.vertexAt(i);
        mst.addVertex(node->getValue().data(), node->getRef());
    }

    Vector<bool>   inTree = graph_detail::filled<bool>(n, false);
    Vector<bool>   hasKey = graph_detail::filled<bool>(n, false);
    Vector<W>      key    = graph_detail::filled<W>(n, W{});
    Vector<size_t> parent = graph_detail::filled<size_t>(n, G::npos);

    for (size_t root = 0; root < n; ++root) {   // una pasada por componente
        if (inTree[root].getValue())
            continue;

        MinHeap<W> heap;
        heap.push(W{}, static_cast<Ref>(root));
        hasKey[root].setValue(true);

        while (!heap.empty()) {
            const size_t u = static_cast<size_t>(heap.pop().getRef());
            if (inTree[u].getValue())
                continue;                       // entrada vieja
            inTree[u].setValue(true);

            if (parent[u].getValue() != G::npos)
                mst.addEdge(g.vertexAt(parent[u].getValue())->getRef(),
                            g.vertexAt(u)->getRef(),
                            key[u].getValue());

            const auto& adj = g.vertexAt(u)->getValue().adjacency();
            for (size_t i = 0; i < adj.size(); ++i) {
                const size_t v = g.indexOf(adj[i].getRef());
                const W&     w = adj[i].getValue();

                if (!inTree[v].getValue() && (!hasKey[v].getValue() || w < key[v].getValue())) {
                    hasKey[v].setValue(true);
                    key[v].setValue(w);
                    parent[v].setValue(u);
                    heap.push(w, static_cast<Ref>(v));
                }
            }
        }
    }
    return mst;
}

/// @brief Suma de los pesos de todas las aristas (cada arista se cuenta una vez).
template <typename G>
typename G::weight_type totalWeight(const G& g) {
    using W = typename G::weight_type;

    auto lock = g.readLock();
    W total{};
    for (size_t i = 0; i < g.vertexCount(); ++i) {
        const auto* node = g.vertexAt(i);
        const auto& adj  = node->getValue().adjacency();
        for (size_t j = 0; j < adj.size(); ++j)
            if (node->getRef() < adj[j].getRef())   // u < v: cada arista una vez
                total = total + adj[j].getValue();
    }
    return total;
}

#endif // __GRAPH_ALGORITHMS_H__
