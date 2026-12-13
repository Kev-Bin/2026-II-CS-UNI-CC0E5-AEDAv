/**
 * @file UndirectedGraph.h
 * @brief Grafo no dirigido ponderado con listas de adyacencia (GraphVertex, GraphTraits, UndirectedGraph).
 *
 * Solo guarda la estructura (vértices y aristas). Los algoritmos viven aparte:
 * GraphAlgorithms.h (componentes, ciclos, bipartito, Prim) y AStar.h
 * (A* y Dijkstra). Esos algoritmos solo usan la API de lectura pública.
 */
#ifndef __UNDIRECTED_GRAPH_H__
#define __UNDIRECTED_GRAPH_H__

#include <functional>
#include <mutex>
#include <ostream>
#include "../vector.h"
#include "../Trees/HashTable.h"
#include "../../Container.h"
#include "../../../types.h"

/**
 * @brief Vértice: el dato del usuario y su lista de adyacencia.
 *
 * Cada arista de la lista es un GeneralNode<W> con el formato
 * <tt>(peso, idVecino)</tt>: el valor es el peso y la Ref es el id del vecino.
 * El id del propio vértice no se guarda aquí; lo guarda el GeneralNode que
 * envuelve al vértice dentro del grafo (getRef()).
 *
 * @tparam T Dato del vértice (p. ej. un punto con coordenadas).
 * @tparam W Tipo del peso de las aristas.
 */
template <typename T, typename W>
class GraphVertex {

public:

    using value_type  = T;           ///< Dato del vértice.
    using weight_type = W;           ///< Peso de las aristas.
    using Adjacency   = Vector<W>;   ///< Lista de adyacencia: nodos (peso, idVecino).

private:

    T           m_data{};   ///< Dato del vértice.
    Adjacency   m_adj;      ///< Aristas incidentes.

public:

    /// @brief Vértice con dato por defecto (lo exige new Node[n] en Vector).
    GraphVertex() = default;
    /// @brief Vértice sin aristas. @param data Dato del vértice.
    explicit GraphVertex(const T& data) : m_data(data) {}

    /// @brief Dato del vértice. @return Referencia al dato.
    T&                  data()              { return m_data; }
    /// @copydoc data()
    const T&            data() const        { return m_data; }
    /// @brief Lista de adyacencia. @return Referencia a la lista.
    Adjacency&          adjacency()         { return m_adj; }
    /// @copydoc adjacency()
    const Adjacency&    adjacency() const   { return m_adj; }

    /**
     * @brief Igualdad que exige Vector (indexOf/remove comparan valor y Ref).
     *
     * La identidad de un vértice la da su id (la Ref del nodo que lo envuelve),
     * que es único en el grafo; por eso dos GraphVertex siempre se consideran
     * iguales y la búsqueda se decide por la Ref. Así T no necesita operator==.
     */
    friend bool operator==(const GraphVertex&, const GraphVertex&) { return true; }
};

/**
 * @brief Traits del grafo: dato, peso, nodo e iteradores sobre los vértices.
 *
 * El comparador (std::less<T>) solo existe porque Container lo exige; el grafo
 * no ordena sus vértices.
 *
 * @tparam T Dato del vértice.
 * @tparam W Peso de las aristas.
 */
template <typename T, typename W = double>
struct GraphTraits : public CompareTraits<T, std::less<T>> {
    using Weight                = W;                                ///< Peso de las aristas.
    using Vertex                = GraphVertex<T, W>;                ///< Vértice (dato + adyacencia).
    using Node                  = GeneralNode<Vertex>;              ///< (vértice, id).
    using ForwardIterator       = VectorForwardIterator<Node>;      ///< Recorre los vértices.
    using ConstForwardIterator  = VectorForwardIterator<Node, true>;///< Recorre los vértices (solo lectura).
};

/**
 * @brief Grafo no dirigido, simple y ponderado, con listas de adyacencia.
 *
 * @par Vértices y aristas
 * Cada vértice guarda un dato @c T y un identificador único de tipo Ref.
 * Una tabla hash traduce el identificador a su posición en el vector de
 * vértices. Al borrar un vértice, se eliminan sus aristas incidentes y el
 * último vértice puede ocupar su posición. Usa los identificadores para
 * referirte a los vértices entre operaciones.
 * addEdge() almacena una entrada (peso, vecino) en cada extremo. edgeCount()
 * cuenta cada arista una sola vez. Un bucle, una arista repetida o un extremo
 * ausente hacen que addEdge() devuelva @c false.
 *
 * @par Uso de la API
 * addVertex() y removeVertex() indican con su retorno si se modificó el grafo.
 * Container::push() y Container::remove() también agregan o borran vértices
 * usando la Ref como identificador. El dato del vértice se actualiza con
 * setValue() y se consulta con getValue().
 * @code{.cpp}
 * UndirectedGraph<std::string> graph;
 * graph.addVertex("A", 10);
 * graph.addVertex("B", 20);
 * graph.addEdge(10, 20, 2.5);
 * graph.bfs(10, [](Ref id, const std::string& label) {
 *     std::cout << id << ' ' << label << '\n';
 * });
 * @endcode
 *
 * @par Recorrido y concurrencia
 * bfs() y dfs() recorren la componente alcanzable desde el origen y toman
 * el mutex durante toda la visita. El visitante recibe el identificador y el
 * dato de cada vértice. Debe evitar llamadas al mismo grafo que tomen el mutex.
 * Las consultas simples y los iteradores requieren sincronización externa
 * cuando hay mutaciones concurrentes. Usa readLock() para agrupar lecturas y
 * copia los datos que necesites conservar después de liberar el bloqueo.
 * Los algoritmos de @ref GraphAlgorithms.h y @ref AStar.h toman su propio bloqueo.
 *
 * @tparam T      Dato del vértice.
 * @tparam W      Peso de las aristas (debe admitir +, < y W{1}).
 * @tparam Traits Traits del grafo.
 * @see GraphVertex, GraphTraits, GraphSnapshot
 */
template <typename T, typename W = double, typename Traits = GraphTraits<T, W>>
class UndirectedGraph :
    public Container<Traits, UndirectedGraph<T, W, Traits>> {

public:

    using Parent                = Container<Traits, UndirectedGraph<T, W, Traits>>;

    using value_type            = typename Parent::value_type;   ///< T.
    using weight_type           = W;                             ///< Peso.
    using Vertex                = typename Traits::Vertex;       ///< Dato + adyacencia.
    using Node                  = typename Parent::Node;         ///< (Vertex, id).
    using Adjacency             = typename Vertex::Adjacency;    ///< Vector<W>.
    using Edge                  = typename Adjacency::Node;      ///< (peso, idVecino).

    using ForwardIterator       = typename Parent::ForwardIterator;
    using ConstForwardIterator  = typename Parent::ConstForwardIterator;

    /// @brief Posición inválida: la devuelve indexOf() si el id no existe.
    static constexpr size_t npos = static_cast<size_t>(-1);

protected:

    using Parent::m_mutex;

    Vector<Vertex>  m_vertices;         ///< Vértices; la Ref de cada nodo es su id.
    HashTable<Ref>  m_index;            ///< id -> posición en m_vertices.
    size_t          m_edgeCount = 0;    ///< Número de aristas (cada una cuenta una vez).

    // ------------------------------------------------------------------
    // Ayudantes sin mutex
    // ------------------------------------------------------------------

    /// @brief Posición del vecino @p id en @p adj, o npos.
    static size_t findNeighbor(const Adjacency& adj, Ref id) {
        for (size_t i = 0; i < adj.size(); ++i)
            if (adj[i].getRef() == id)
                return i;
        return npos;
    }

    /// @brief Borra la arista hacia @p id de @p adj (la última ocupa su lugar).
    static bool eraseNeighbor(Adjacency& adj, Ref id) {
        const size_t i = findNeighbor(adj, id);
        if (i == npos)
            return false;

        const size_t last = adj.size() - 1;
        if (i != last)
            adj[i] = adj[last];
        adj.pop_back();
        return true;
    }

    size_t internalIndexOf(Ref id) const {
        const Ref* pos = m_index.find(id);
        return pos ? static_cast<size_t>(*pos) : npos;
    }

    bool internalAddVertex(const value_type& value, Ref id) {
        if (m_index.contains(id))
            return false;

        m_index.push(id, static_cast<Ref>(m_vertices.size()));
        m_vertices.pushBack(Vertex(value), id);
        return true;
    }

    bool internalRemoveVertex(Ref id) {
        const size_t idx = internalIndexOf(id);
        if (idx == npos)
            return false;

        // 1. Quitar las aristas incidentes de la lista de cada vecino.
        const Adjacency& adj = m_vertices[idx].getValue().adjacency();
        for (size_t i = 0; i < adj.size(); ++i) {
            const size_t nb = internalIndexOf(adj[i].getRef());
            eraseNeighbor(m_vertices[nb].getValue().adjacency(), id);
        }
        m_edgeCount -= adj.size();

        // 2. El último vértice ocupa su lugar y se actualiza su posición.
        const size_t last = m_vertices.size() - 1;
        if (idx != last) {
            m_vertices[idx] = m_vertices[last];
            m_index.push(m_vertices[idx].getRef(), static_cast<Ref>(idx));
        }
        m_vertices.pop_back();
        m_index.remove(id);
        return true;
    }

    bool internalAddEdge(Ref u, Ref v, const W& weight) {
        if (u == v)
            return false;                       // grafo simple: sin bucles

        const size_t iu = internalIndexOf(u);
        const size_t iv = internalIndexOf(v);
        if (iu == npos || iv == npos)
            return false;

        Adjacency& adjU = m_vertices[iu].getValue().adjacency();
        if (findNeighbor(adjU, v) != npos)
            return false;                       // grafo simple: sin aristas repetidas

        adjU.pushBack(weight, v);
        m_vertices[iv].getValue().adjacency().pushBack(weight, u);
        ++m_edgeCount;
        return true;
    }

    bool internalRemoveEdge(Ref u, Ref v) {
        const size_t iu = internalIndexOf(u);
        const size_t iv = internalIndexOf(v);
        if (iu == npos || iv == npos)
            return false;

        if (!eraseNeighbor(m_vertices[iu].getValue().adjacency(), v))
            return false;

        eraseNeighbor(m_vertices[iv].getValue().adjacency(), u);
        --m_edgeCount;
        return true;
    }

    // ------------------------------------------------------------------
    // Patrón internal* de Container
    // ------------------------------------------------------------------

    /// @brief Agrega el vértice (value, id); si el id ya existe no hace nada.
    void internalPush(const value_type& value, Ref id) override { internalAddVertex(value, id); }

    /// @brief Borra el vértice @p id y sus aristas; el valor se ignora.
    void internalRemove(const value_type&, Ref id) override { internalRemoveVertex(id); }

    void internalClear() override {
        m_vertices.clear();
        m_index.clear();
        m_edgeCount = 0;
    }

    Parent& internalCopy(const UndirectedGraph& another) override {
        Parent::internalCopy(another);

        if (this != &another) {
            m_vertices  = another.m_vertices;
            m_index     = another.m_index;
            m_edgeCount = another.m_edgeCount;
        }

        return *this;
    }

public:

    /// @brief Grafo vacío.
    UndirectedGraph() = default;

    /// @brief Copia profunda. @param another Grafo de origen.
    UndirectedGraph(const UndirectedGraph& another) : Parent() { this->copy(another); }

    /// @brief Copia profunda (toma ambos mutex). @param another Grafo de origen. @return Este grafo.
    UndirectedGraph& operator=(const UndirectedGraph& another) {
        this->copy(another);
        return *this;
    }

    ~UndirectedGraph() override = default;

    // ------------------------------------------------------------------
    // Modificación (toman el mutex)
    // ------------------------------------------------------------------

    /**
     * @brief Agrega un vértice.
     * @param value Dato del vértice.
     * @param id    Identificador único.
     * @return false si el id ya existe.
     */
    bool addVertex(const value_type& value, Ref id) {
        std::scoped_lock lock(m_mutex);
        return internalAddVertex(value, id);
    }

    /**
     * @brief Borra un vértice y todas sus aristas.
     * @param id Identificador del vértice.
     * @return false si el vértice no existe.
     */
    bool removeVertex(Ref id) {
        std::scoped_lock lock(m_mutex);
        return internalRemoveVertex(id);
    }

    /**
     * @brief Agrega la arista no dirigida u–v.
     * @param u      Extremo.
     * @param v      Extremo.
     * @param weight Peso (por defecto 1).
     * @return false si falta un vértice, si u == v o si la arista ya existe.
     */
    bool addEdge(Ref u, Ref v, const W& weight = W{1}) {
        std::scoped_lock lock(m_mutex);
        return internalAddEdge(u, v, weight);
    }

    /**
     * @brief Borra la arista u–v.
     * @param u Primer extremo.
     * @param v Segundo extremo.
     * @return false si la arista no existe.
     */
    bool removeEdge(Ref u, Ref v) {
        std::scoped_lock lock(m_mutex);
        return internalRemoveEdge(u, v);
    }

    /**
     * @brief Cambia el dato de un vértice.
     * @param id Identificador del vértice.
     * @param value Nuevo dato.
     * @return false si el vértice no existe.
     */
    bool setValue(Ref id, const value_type& value) {
        std::scoped_lock lock(m_mutex);
        const size_t idx = internalIndexOf(id);
        if (idx == npos)
            return false;
        m_vertices[idx].getValue().data() = value;
        return true;
    }

    // ------------------------------------------------------------------
    // Consultas de lectura (sin mutex; ver readLock())
    // ------------------------------------------------------------------

    /**
     * @brief Adquiere el mutex exclusivo del grafo para agrupar lecturas.
     *
     * Mientras se mantenga el bloqueo, usa las consultas de lectura como
     * vertexAt(), neighbors() y getValue(). Libéralo antes de llamar a una
     * mutación, a bfs(), a dfs() o a un algoritmo que adquiera el mismo mutex.
     * @return Bloqueo que libera el mutex cuando se destruye.
     */
    [[nodiscard]] std::unique_lock<std::mutex> readLock() const {
        return std::unique_lock<std::mutex>(m_mutex);
    }

    /// @brief Indica si el grafo carece de vértices.
    bool    empty()       const override { return m_vertices.empty(); }
    /// @brief Número de vértices almacenados.
    size_t  vertexCount() const          { return m_vertices.size(); }
    /// @brief Número de aristas no dirigidas, una por cada par de extremos conectado.
    size_t  edgeCount()   const          { return m_edgeCount; }

    /// @brief Indica si existe el vértice @p id.
    bool hasVertex(Ref id) const { return internalIndexOf(id) != npos; }

    /// @brief Indica si existe la arista u–v.
    bool hasEdge(Ref u, Ref v) const { return weight(u, v) != nullptr; }

    /// @brief Posición del vértice @p id (0 .. vertexCount()-1), o npos.
    size_t indexOf(Ref id) const { return internalIndexOf(id); }

    /// @brief Puntero prestado al vértice en @p index, o nullptr si está fuera del vector.
    const Node* vertexAt(size_t index) const {
        return index < m_vertices.size() ? &m_vertices[index] : nullptr;
    }

    /// @brief Puntero prestado al dato del vértice @p id, o nullptr si no existe.
    const value_type* getValue(Ref id) const {
        const size_t idx = internalIndexOf(id);
        return idx == npos ? nullptr : &m_vertices[idx].getValue().data();
    }

    /// @brief Lista prestada de aristas de @p id como nodos (peso, idVecino), o nullptr si no existe.
    const Adjacency* neighbors(Ref id) const {
        const size_t idx = internalIndexOf(id);
        return idx == npos ? nullptr : &m_vertices[idx].getValue().adjacency();
    }

    /// @brief Grado del vértice @p id (0 si no existe).
    size_t degree(Ref id) const {
        const Adjacency* adj = neighbors(id);
        return adj ? adj->size() : 0;
    }

    /// @brief Puntero prestado al peso de la arista u–v, o nullptr si no existe.
    const W* weight(Ref u, Ref v) const {
        const Adjacency* adj = neighbors(u);
        if (!adj)
            return nullptr;
        const size_t i = findNeighbor(*adj, v);
        return i == npos ? nullptr : &(*adj)[i].getValue();
    }

    // ------------------------------------------------------------------
    // Recorridos (toman el mutex durante todo el recorrido)
    // ------------------------------------------------------------------

    /**
     * @brief Recorrido en anchura desde @p start.
     * @tparam Visit Invocable con (Ref id, const T& dato).
     * @param start Identificador del vértice de origen.
     * @param visit Función llamada una vez por vértice alcanzable bajo el mutex.
     * @return false si @p start no existe.
     */
    template <typename Visit>
    bool bfs(Ref start, Visit visit) const {
        std::scoped_lock lock(m_mutex);

        const size_t s = internalIndexOf(start);
        if (s == npos)
            return false;

        Vector<bool> seen;
        for (size_t i = 0; i < m_vertices.size(); ++i)
            seen.pushBack(false, 0);

        Vector<size_t> queue;           // (posición, id); se consume desde head
        queue.pushBack(s, start);
        seen[s].setValue(true);

        for (size_t head = 0; head < queue.size(); ++head) {
            const size_t idx = queue[head].getValue();
            const Node& node = m_vertices[idx];
            visit(node.getRef(), node.getValue().data());

            const Adjacency& adj = node.getValue().adjacency();
            for (size_t i = 0; i < adj.size(); ++i) {
                const size_t nb = internalIndexOf(adj[i].getRef());
                if (!seen[nb].getValue()) {
                    seen[nb].setValue(true);
                    queue.pushBack(nb, adj[i].getRef());
                }
            }
        }
        return true;
    }

    /**
     * @brief Recorrido en profundidad (iterativo, con pila) desde @p start.
     *
     * Visita a los vecinos en el orden de la lista de adyacencia, igual que
     * la versión recursiva.
     *
     * @tparam Visit Invocable con (Ref id, const T& dato).
     * @param start Identificador del vértice de origen.
     * @param visit Función llamada una vez por vértice alcanzable bajo el mutex.
     * @return false si @p start no existe.
     */
    template <typename Visit>
    bool dfs(Ref start, Visit visit) const {
        std::scoped_lock lock(m_mutex);

        const size_t s = internalIndexOf(start);
        if (s == npos)
            return false;

        Vector<bool> seen;
        for (size_t i = 0; i < m_vertices.size(); ++i)
            seen.pushBack(false, 0);

        Vector<size_t> stack;           // (posición, id)
        stack.pushBack(s, start);

        while (!stack.empty()) {
            const size_t idx = stack.pop_back().getValue();
            if (seen[idx].getValue())
                continue;
            seen[idx].setValue(true);

            const Node& node = m_vertices[idx];
            visit(node.getRef(), node.getValue().data());

            // Se apilan al revés para visitar en el orden de la lista.
            const Adjacency& adj = node.getValue().adjacency();
            for (size_t i = adj.size(); i > 0; --i) {
                const size_t nb = internalIndexOf(adj[i - 1].getRef());
                if (!seen[nb].getValue())
                    stack.pushBack(nb, adj[i - 1].getRef());
            }
        }
        return true;
    }

    // ------------------------------------------------------------------
    // Iteración sobre los vértices (sin mutex)
    // ------------------------------------------------------------------

    ForwardIterator       begin()        override { return m_vertices.begin(); }
    ForwardIterator       end()          override { return m_vertices.end(); }
    ConstForwardIterator  cbegin() const override { return m_vertices.cbegin(); }
    ConstForwardIterator  cend()   const override { return m_vertices.cend(); }

    /**
     * @brief Escribe una línea por vértice: <tt>(dato,id): [(peso,vecino) ...]</tt>.
     *
     * Requiere operator<< para T y W.
     */
    friend std::ostream& operator<<(std::ostream& os, const UndirectedGraph& graph) {
        std::scoped_lock lock(graph.m_mutex);

        for (size_t i = 0; i < graph.m_vertices.size(); ++i) {
            const Node& node = graph.m_vertices[i];
            const Adjacency& adj = node.getValue().adjacency();

            os << (i ? "\n" : "") << '(' << node.getValue().data() << ',' << node.getRef() << "): [";
            for (size_t j = 0; j < adj.size(); ++j)
                os << (j ? " " : "") << '(' << adj[j].getValue() << ',' << adj[j].getRef() << ')';
            os << ']';
        }
        return os;
    }
};

#endif // __UNDIRECTED_GRAPH_H__
