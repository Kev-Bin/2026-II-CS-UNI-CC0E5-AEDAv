// Demo de UndirectedGraph: estructura, operaciones ilegales, recorridos,
// algoritmos (GraphAlgorithms.h) y caminos mas cortos con Dijkstra y A*
// (AStar.h).
//
// Grafo de prueba: una cuadricula de 3x3 intersecciones (A..I) separadas
// 2 km, con dos tramos lentos (B-E y la diagonal A-E pesan 3) y un punto
// aislado K. Los pesos nunca son menores que la distancia en linea recta,
// asi que la heuristica euclidiana es admisible.
//
//   G(0,4) -- H(2,4) -- I(4,4)
//     |         |         |
//   D(0,2) -- E(2,2) -- F(4,2)        K(8,8) aislado
//     |      /  |3        |
//   A(0,0) -- B(2,0) -- C(4,0)        A-E pesa 3

#include <cmath>
#include <iomanip>
#include "Demos.h"
#include "GraphExamples.h"
#include "DemoUtils.h"
#include "../containers/containers/Graphs/UndirectedGraph.h"
#include "../containers/containers/Graphs/GraphAlgorithms.h"
#include "../containers/containers/Graphs/AStar.h"

namespace {

using namespace graph_examples;

// Nombres de los vertices del camino: "A -> E -> F -> I".
void MostrarCamino(const Grafo& g, const char* titulo, const PathResult<double>& r) {
    cout << titulo << ": ";
    if (!r.found) {
        cout << "sin camino (expandidos: " << r.expanded << ")\n";
        return;
    }
    for (size_t i = 0; i < r.path.size(); ++i)
        cout << (i ? " -> " : "") << *g.getValue(r.path[i].getValue());
    cout << " | costo " << r.cost << " | expandidos " << r.expanded << '\n';
}

void MostrarResumen(const Grafo& g) {
    cout << "vertices: " << g.vertexCount() << " | aristas: " << g.edgeCount()
         << " | componentes: " << connectedComponents(g)
         << " | conexo: " << isConnected(g)
         << " | ciclo: " << hasCycle(g)
         << " | bipartito: " << isBipartite(g) << '\n';
}

void PruebasEstructura(Grafo& g) {
    Section("GRAFO INICIAL (dato,id): [(peso,vecino) ...]");
    cout << g << '\n';
    MostrarResumen(g);
    cout << "grado(E=5): " << g.degree(5) << " | peso(A,E): " << *g.weight(1, 5)
         << " | hasEdge(A,I): " << g.hasEdge(1, 9) << '\n';

    Section("OPERACIONES ILEGALES (devuelven false, no lanzan)");
    cout << "addVertex(id 1 repetido): " << g.addVertex({'Z', 9, 9}, 1) << '\n';
    cout << "addEdge(A, A) bucle:      " << g.addEdge(1, 1) << '\n';
    cout << "addEdge(A, B) repetida:   " << g.addEdge(1, 2) << '\n';
    cout << "addEdge(A, 99) sin vert.: " << g.addEdge(1, 99) << '\n';
    cout << "removeEdge(A, I):         " << g.removeEdge(1, 9) << '\n';
    cout << "removeVertex(99):         " << g.removeVertex(99) << '\n';
    cout << "getValue(99):             " << (g.getValue(99) ? "encontrado" : "nullptr") << '\n';
    cout << "aristas siguen siendo:    " << g.edgeCount() << '\n';
}

void PruebasRecorridos(const Grafo& g) {
    Section("RECORRIDOS DESDE A");
    auto imprimir = [](Ref, const Punto& p) { cout << p << ' '; };
    cout << "BFS: "; g.bfs(1, imprimir); cout << '\n';
    cout << "DFS: "; g.dfs(1, imprimir); cout << '\n';
    cout << "BFS desde 99 (no existe): " << g.bfs(99, imprimir) << '\n';
}

void PruebasCaminos(const Grafo& g) {
    Section("CAMINO MAS CORTO A -> I");
    MostrarCamino(g, "Dijkstra", dijkstra(g, 1, 9));
    MostrarCamino(g, "A*      ", aStar(g, 1, 9, Euclidiana));

    Section("CAMINOS ESPECIALES");
    MostrarCamino(g, "A* A -> A        ", aStar(g, 1, 1, Euclidiana));
    MostrarCamino(g, "A* A -> K aislado", aStar(g, 1, 10, Euclidiana));
    MostrarCamino(g, "A* A -> 99       ", aStar(g, 1, 99, Euclidiana));
}

void PruebasMST(const Grafo& g) {
    Section("ARBOL DE EXPANSION MINIMA (Prim)");
    Grafo mst = primMST(g);
    cout << mst << '\n';
    cout << "peso total grafo: " << totalWeight(g) << " | peso total MST: " << totalWeight(mst) << '\n';
    MostrarResumen(mst);
}

void PruebasModificacion(const Grafo& original) {
    Section("COPIA Y BORRADO (sobre una copia)");
    Grafo copia = original;
    cout << "removeVertex(E=5): " << copia.removeVertex(5) << '\n';
    cout << "removeEdge(C, F):  " << copia.removeEdge(3, 6) << '\n';
    cout << copia << '\n';
    MostrarResumen(copia);
    MostrarCamino(copia, "A* A -> I en la copia", aStar(copia, 1, 9, Euclidiana));

    cout << "original intacto -> aristas: " << original.edgeCount()
         << " | hasVertex(E): " << original.hasVertex(5) << '\n';

    Section("GRAFO BIPARTITO (camino A-B-C-D, sin ciclos)");
    Grafo linea;
    linea.addVertex({'A'}, 1); linea.addVertex({'B'}, 2);
    linea.addVertex({'C'}, 3); linea.addVertex({'D'}, 4);
    linea.addEdge(1, 2); linea.addEdge(2, 3); linea.addEdge(3, 4);
    MostrarResumen(linea);
    linea.addEdge(4, 1);                // cierra un ciclo par: sigue bipartito
    cout << "tras addEdge(D, A): "; MostrarResumen(linea);
}

} // namespace

void DemoGraph() {
    Grafo g = CrearCuadricula();
    PruebasEstructura(g);
    PruebasRecorridos(g);
    PruebasCaminos(g);
    PruebasMST(g);
    PruebasModificacion(g);
}
