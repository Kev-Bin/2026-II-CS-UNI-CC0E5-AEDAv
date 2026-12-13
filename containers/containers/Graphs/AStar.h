/**
 * @file AStar.h
 * @brief Camino más corto con A* y Dijkstra (Dijkstra = A* con heurística 0).
 *
 * Funciones libres sobre cualquier grafo con la API de lectura de
 * UndirectedGraph. La heurística recibe los datos de los vértices
 * (p. ej. coordenadas), así que el grafo no necesita saber nada de A*.
 *
 * Requisitos:
 * - Pesos no negativos.
 * - Para que A* devuelva el camino óptimo la heurística debe ser admisible:
 *   nunca sobreestimar el costo real que falta hasta el destino. La distancia
 *   en línea recta lo es si cada peso es >= la distancia entre sus extremos.
 */
#ifndef __ASTAR_H__
#define __ASTAR_H__

#include "UndirectedGraph.h"
#include "GraphAlgorithms.h"   // graph_detail::filled
#include "../Heap.h"

/**
 * @brief Resultado de una búsqueda de camino.
 * @tparam W Tipo del peso.
 */
template <typename W>
struct PathResult {
    bool        found    = false;   ///< true si el destino es alcanzable.
    W           cost{};             ///< Costo total del camino (si found).
    Vector<Ref> path;               ///< Ids del origen al destino; el valor es el id y la Ref la posición en el camino.
    size_t      expanded = 0;       ///< Vértices cerrados (sacados del heap) durante la búsqueda.
};

/// @brief Tipo de evento emitido durante la búsqueda A*.
enum class AStarStep {
    Open,  ///< Inserta o reabre un vértice en la cola de prioridad.
    Expand ///< Extrae un vértice vigente y lo marca como cerrado.
};

/**
 * @brief Datos entregados al observador de la búsqueda A*.
 * @tparam W Tipo del peso y de las estimaciones.
 */
template <typename W>
struct AStarEvent {
    AStarStep step; ///< Tipo de evento.
    Ref vertex; ///< Identificador del vértice del evento.
    Ref parent; ///< Predecesor para Open. En el origen y en Expand coincide con @c vertex.
    W g; ///< Costo conocido desde el origen hasta el vértice.
    W h; ///< Estimación al destino para Open. En Expand se inicializa por defecto.
    W f; ///< Prioridad g + h para Open. En Expand se inicializa por defecto.
};

/**
 * @brief Camino de menor costo de @p source a @p target con A*.
 *
 * - f(v) = g(v) + h(v): g es el costo conocido desde el origen y h la
 *   estimación hasta el destino. El heap (MinHeap<W>) se ordena por f.
 * - Inserción perezosa: al mejorar g(v) se vuelve a insertar v; las
 *   entradas viejas se descartan cuando salen porque v ya está cerrado.
 * - Si una heurística admisible pero no consistente mejora un vértice ya
 *   cerrado, este se reabre; así el resultado sigue siendo óptimo.
 *
 * @tparam G         Grafo (UndirectedGraph u otro con la misma API de lectura).
 * @tparam Heuristic Invocable <tt>W h(const T& actual, const T& destino)</tt>.
 * @tparam Observer  Invocable que recibe un AStarEvent del tipo de peso del grafo.
 * @param g         Grafo.
 * @param source    Id del origen.
 * @param target    Id del destino.
 * @param heuristic Estimación del costo restante.
 * @param observe   Observador ejecutado bajo readLock(). Debe limitarse a registrar datos.
 * @return PathResult; found == false si algún id no existe o no hay camino.
 */
template <typename G, typename Heuristic, typename Observer>
PathResult<typename G::weight_type> aStar(const G& g, Ref source, Ref target,
                                        Heuristic heuristic, Observer&& observe) {
    using W = typename G::weight_type;

    enum : int { kUnseen = 0, kOpen = 1, kClosed = 2 };

    PathResult<W> result;
    auto lock = g.readLock();

    const size_t s = g.indexOf(source);
    const size_t t = g.indexOf(target);
    if (s == G::npos || t == G::npos)
        return result;

    const size_t n = g.vertexCount();
    const auto&  goal = g.vertexAt(t)->getValue().data();
    auto h = [&](size_t idx) { return heuristic(g.vertexAt(idx)->getValue().data(), goal); };

    Vector<int>    state  = graph_detail::filled<int>(n, kUnseen);
    Vector<W>      gScore = graph_detail::filled<W>(n, W{});
    Vector<size_t> parent = graph_detail::filled<size_t>(n, G::npos);

    MinHeap<W> open;                    // (f, posición)
    state[s].setValue(kOpen);
    const W initial = h(s);
    open.push(initial, static_cast<Ref>(s));
    observe(AStarEvent<W>{AStarStep::Open, source, source, W{}, initial, initial});

    while (!open.empty()) {
        const size_t u = static_cast<size_t>(open.pop().getRef());
        if (state[u].getValue() == kClosed)
            continue;                   // entrada vieja

        state[u].setValue(kClosed);
        ++result.expanded;
        const Ref current = g.vertexAt(u)->getRef();
        observe(AStarEvent<W>{AStarStep::Expand, current, current, gScore[u].getValue(), W{}, W{}});

        if (u == t)
            break;

        const auto& adj = g.vertexAt(u)->getValue().adjacency();
        for (size_t i = 0; i < adj.size(); ++i) {
            const size_t v    = g.indexOf(adj[i].getRef());
            const W      cand = gScore[u].getValue() + adj[i].getValue();

            if (state[v].getValue() == kUnseen || cand < gScore[v].getValue()) {
                gScore[v].setValue(cand);
                parent[v].setValue(u);
                state[v].setValue(kOpen);   // también reabre un vértice cerrado
                const W estimate = h(v);
                const W priority = cand + estimate;
                open.push(priority, static_cast<Ref>(v));
                observe(AStarEvent<W>{AStarStep::Open, adj[i].getRef(), current,
                                      cand, estimate, priority});
            }
        }
    }

    if (state[t].getValue() != kClosed)
        return result;                  // no hay camino

    result.found = true;
    result.cost  = gScore[t].getValue();

    // Reconstrucción: de t al origen siguiendo parent, luego se invierte.
    Vector<size_t> reversed;
    for (size_t v = t; v != G::npos; v = parent[v].getValue())
        reversed.pushBack(v, 0);

    for (size_t i = reversed.size(); i > 0; --i) {
        const Ref id = g.vertexAt(reversed[i - 1].getValue())->getRef();
        result.path.pushBack(id, static_cast<Ref>(reversed.size() - i));
    }
    return result;
}

/**
 * @brief Ejecuta A* sin registrar eventos.
 * @tparam G Grafo con la interfaz de lectura de UndirectedGraph.
 * @tparam Heuristic Invocable que estima el costo entre los datos de dos vértices.
 * @param g Grafo.
 * @param source Identificador del origen.
 * @param target Identificador del destino.
 * @param heuristic Estimación del costo restante.
 * @return Resultado con el camino y el costo si se alcanza el destino.
 */
template <typename G, typename Heuristic>
PathResult<typename G::weight_type> aStar(const G& g, Ref source, Ref target, Heuristic heuristic) {
    return aStar(g, source, target, heuristic, [](const auto&) {});
}

/**
 * @brief Camino de menor costo con Dijkstra: A* con heurística 0.
 * @return Igual que aStar().
 */
template <typename G>
PathResult<typename G::weight_type> dijkstra(const G& g, Ref source, Ref target) {
    using W = typename G::weight_type;
    using T = typename G::value_type;
    return aStar(g, source, target, [](const T&, const T&) { return W{}; });
}

#endif // __ASTAR_H__
