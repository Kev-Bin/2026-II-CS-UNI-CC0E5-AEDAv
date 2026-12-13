#pragma once

#include <map>
#include <string>
#include <vector>
#include "../types.h"

struct GraphSnapshot {
    struct Vertex { std::string label; double x, y; };
    struct Edge { Ref from, to; double weight; };
    std::map<Ref, Vertex> vertices;
    std::vector<Edge> edges;

    GraphSnapshot() = default;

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
