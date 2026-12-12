#pragma once
#include <cmath>
#include <ostream>
#include "../containers/containers/Graphs/UndirectedGraph.h"

namespace graph_examples {
struct Punto {
    char   nombre = '?';
    double x = 0, y = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Punto& p) { return os << p.nombre; }

using Grafo = UndirectedGraph<Punto, double>;

inline double Euclidiana(const Punto& a, const Punto& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

inline Grafo CrearCuadricula() {
    Grafo g;
    const Punto puntos[] = {
        {'A', 0, 0}, {'B', 2, 0}, {'C', 4, 0},
        {'D', 0, 2}, {'E', 2, 2}, {'F', 4, 2},
        {'G', 0, 4}, {'H', 2, 4}, {'I', 4, 4},
        {'K', 8, 8},
    };
    Ref id = 1;
    for (const Punto& p : puntos)
        g.addVertex(p, id++);           // A=1, B=2, ..., I=9, K=10

    const struct { Ref u, v; double w; } aristas[] = {
        {1, 2, 2}, {2, 3, 2},                       // A-B, B-C
        {4, 5, 2}, {5, 6, 2},                       // D-E, E-F
        {7, 8, 2}, {8, 9, 2},                       // G-H, H-I
        {1, 4, 2}, {4, 7, 2},                       // A-D, D-G
        {2, 5, 3}, {5, 8, 2},                       // B-E (lento), E-H
        {3, 6, 2}, {6, 9, 2},                       // C-F, F-I
        {1, 5, 3},                                  // A-E diagonal
    };
    for (const auto& a : aristas)
        g.addEdge(a.u, a.v, a.w);

    return g;
}

inline constexpr int anchoMapa = 24;
inline constexpr int altoMapa = 15;

inline constexpr Ref IdMapa(int x, int y) {
    return static_cast<Ref>(1 + y * anchoMapa + x);
}

inline Grafo CrearMapa() {
    auto transitable = [](int x, int y) {
        return !(x >= 10 && x <= 12 && y >= 3 && y <= 12 && y != 9);
    };
    Grafo g;
    for (int y = 0; y < altoMapa; ++y) {
        for (int x = 0; x < anchoMapa; ++x) {
            if (!transitable(x, y))
                continue;
            const Ref id = IdMapa(x, y);
            g.addVertex({'?', static_cast<double>(x), static_cast<double>(y)}, id);
            if (x > 0 && transitable(x - 1, y))
                g.addEdge(IdMapa(x - 1, y), id, 1);
            if (y > 0 && transitable(x, y - 1))
                g.addEdge(IdMapa(x, y - 1), id, 1);
        }
    }
    return g;
}
}
