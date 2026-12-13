/** @file GraphSnapshot.h
 * @brief Proyección de un grafo no dirigido a los datos que necesita el visor.
 */
#pragma once

#include <map>
#include <string>
#include <vector>
#include "../types.h"

/// @brief Copia del grafo con etiquetas y coordenadas para dibujarlo.
struct GraphSnapshot {
    /// @brief Representación de un vértice en el plano.
    struct Vertex {
        std::string label; ///< Texto del vértice.
        double x, y; ///< Coordenadas en el plano XY.
    };
    /// @brief Arista no dirigida orientada del identificador menor al mayor para almacenarla una sola vez.
    struct Edge {
        Ref from, to; ///< Identificadores de los extremos.
        double weight; ///< Peso de la arista.
    };
    std::map<Ref, Vertex> vertices; ///< Vértices indexados por su identificador.
    std::vector<Edge> edges; ///< Una entrada por arista.

    /// @brief Construye una copia vacía.
    GraphSnapshot() = default;

    /**
     * @brief Copia los vértices y las aristas mientras mantiene el bloqueo de lectura del grafo.
     * @tparam Graph Tipo de grafo con la interfaz de lectura de UndirectedGraph.
     * @tparam Project Invocable que transforma el dato de un vértice en un Vertex.
     * @param graph Grafo de origen.
     * @param project Proyección que aporta el texto y las coordenadas de cada vértice.
     */
    template <typename Graph, typename Project>
    GraphSnapshot(const Graph& graph, Project project) {
        auto lock = graph.readLock();
        for (size_t i = 0; i < graph.vertexCount(); ++i) {
            const auto& node = *graph.vertexAt(i);
            const Ref id = node.getRef();
            vertices.emplace(id, project(node.getValue().data()));
            const auto& adjacent = node.getValue().adjacency();
            for (size_t j = 0; j < adjacent.size(); ++j) {
                if (id < adjacent[j].getRef())
                    edges.push_back({id, adjacent[j].getRef(), adjacent[j].getValue()});
            }
        }
    }
};
