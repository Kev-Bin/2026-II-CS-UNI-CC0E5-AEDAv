#ifndef __EXPRESSIONTREE_H__
#define __EXPRESSIONTREE_H__

#include <cctype>
#include <cstddef>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../Trees/Binary Trees/BinaryTree.h"
#include "../../IO/NodeIO.h"
#include "../../../types.h"

// ---------------------------------------------------------------------------
// Arbol de expresion para las formulas de la hoja de calculo.
//
//   "=A1 + 2 * (B3 - 1)"   ->   +
//                               |-- A1
//                               `-- *
//                                   |-- 2
//                                   `-- -
//                                       |-- B3
//                                       `-- 1
//
// - Hojas:          numeros y referencias a celdas.
// - Nodos internos: operadores binarios (+ - * /) con dos hijos, o el menos
//                   unario (Negate) con un solo hijo (el izquierdo).
// - El Ref de cada nodo es la posicion del token dentro del texto de la
//   formula (sirve para mensajes de error y se ve al imprimir el arbol).
//
// Se reutiliza BinaryTree: guarda la raiz, copia, limpia, imprime y da los
// recorridos. Lo propio de esta clase es como se construye (parse) y como se
// evalua (recorrido en postorden = notacion polaca inversa).
// ---------------------------------------------------------------------------

// Error de sintaxis o de evaluacion.
//   pos  : posicion en el texto de la formula (npos si no aplica).
//   code : texto corto que se muestra dentro de la celda (#ERROR, #DIV/0 ...).
struct FormulaError : std::runtime_error {
    ss_index pos;
    ss_string code;
    FormulaError(const ss_string& msg, ss_index p = ss_string::npos,
                 const ss_string& c = "#ERROR")
        : std::runtime_error(msg), pos(p), code(c) {}
};

// ---------------------------- Operaciones ---------------------------------
// Tabla de operaciones binarias: un arreglo de punteros a funcion. El nodo
// del arbol no guarda el simbolo sino el INDICE de la operacion; al evaluar
// se llama directamente a Operations[indice](a, b), sin switch.
//
//   indice:   0     1     2     3
//   simbolo: '+'   '-'   '*'   '/'
//
// Para agregar una operacion (ej. potencia '^'): se agrega su funcion, su
// simbolo y su indice en el enum, y se ubica en la regla de la gramatica que
// le corresponda segun su precedencia.

using BinaryOperation = ss_number (*)(ss_number, ss_number);

enum OpIndex : ss_index {
    OP_ADD = 0,
    OP_SUB = 1,
    OP_MUL = 2,
    OP_DIV = 3,
    OP_COUNT            // cantidad de operaciones (tamaño de las tablas)
};

ss_number OpAdd(ss_number a, ss_number b) { return a + b; }
ss_number OpSub(ss_number a, ss_number b) { return a - b; }
ss_number OpMul(ss_number a, ss_number b) { return a * b; }
ss_number OpDiv(ss_number a, ss_number b) {
    if (b == 0) throw FormulaError("Division entre cero", ss_string::npos, "#DIV/0");
    return a / b;
}

constexpr BinaryOperation Operations[OP_COUNT] = { OpAdd, OpSub, OpMul, OpDiv };
constexpr ss_char            OpSymbols [OP_COUNT] = { '+',   '-',   '*',   '/'   };

// Simbolo -> indice en la tabla (OP_COUNT si no es un operador).
ss_index OpIndexOf(ss_char symbol) {
    for (ss_index i = 0; i < OP_COUNT; ++i)
        if (OpSymbols[i] == symbol) return i;
    return OP_COUNT;
}

// ------------------------------- Token ------------------------------------

struct Token {
    enum class Kind { Number, CellRef, BinaryOp, Negate };

    Kind        kind   = Kind::Number;
    ss_number      number = 0;     // Kind::Number
    ss_index op     = 0;     // Kind::BinaryOp: indice en Operations[] (OP_ADD, OP_SUB ...)
    ss_index row    = 0;     // Kind::CellRef (base 0)
    ss_index col    = 0;     // Kind::CellRef (base 0)

    static Token Num(ss_number v)                      { Token t; t.kind = Kind::Number;   t.number = v;        return t; }
    static Token Cell(ss_index r, ss_index c) { Token t; t.kind = Kind::CellRef;  t.row = r; t.col = c; return t; }
    static Token Op(ss_index index)              { Token t; t.kind = Kind::BinaryOp; t.op = index;        return t; }
    static Token Neg()                              { Token t; t.kind = Kind::Negate;                        return t; }

    ss_char symbol() const { return OpSymbols[op]; }

    // "B8" a partir de (fila 7, col 1)
    static ss_string CellName(ss_index r, ss_index c) {
        return ss_string(1, ss_char('A' + c)) + std::to_string(r + 1);
    }

    ss_string toString() const {
        switch (kind) {
            case Kind::Number: {
                ss_stringstream os;
                os << number;   // 72 -> "72", 2.5 -> "2.5"
                return os.str();
            }
            case Kind::CellRef:  return CellName(row, col);
            case Kind::BinaryOp: return ss_string(1, symbol()) + "[" + std::to_string(op) + "]";  // "+[0]"
            case Kind::Negate:   return "neg";
        }
        return "?";
    }
};

std::ostream& operator<<(std::ostream& os, const Token& t) { return os << t.toString(); }

// --------------------------- ExpressionTree -------------------------------

struct ExpressionTreeTraits : BinaryTreeTraits<AscendingTraits<Token>, BinaryTreeNode<Token>> {};

class ExpressionTree : public BinaryTree<ExpressionTreeTraits> {

public:

    using Parent     = BinaryTree<ExpressionTreeTraits>;
    using value_type = typename Parent::value_type;     // Token
    using Node       = typename Parent::Node;           // BinaryTreeNode<Token>

    // Devuelve el valor de la celda (fila, col). Puede lanzar FormulaError.
    using CellLookup = std::function<ss_number(ss_index, ss_index)>;

protected:

    using Parent::m_pRoot;
    using Parent::m_mutex;

    // El arbol no se arma con push: su forma la decide la gramatica.
    void internalPush(const value_type&, Ref) override {
        throw std::logic_error("ExpressionTree: use parse() en lugar de push()");
    }
    void internalRemove(const value_type&, Ref) override {
        throw std::logic_error("ExpressionTree: no admite remove()");
    }

public:

    ExpressionTree() = default;
    explicit ExpressionTree(const ss_string& formula) { parse(formula); }
    ExpressionTree(const ExpressionTree& another) : Parent(another) {}

    // Construye el arbol a partir del texto (con o sin '=' inicial).
    // Si hay error de sintaxis lanza FormulaError y el arbol queda vacio.
    void parse(const ss_string& formula) {
        std::scoped_lock lock(m_mutex);
        this->internalClear();

        Parser p(formula);
        m_pRoot = p.parseFormula();
    }

    // Evalua recorriendo el arbol en POSTORDEN: cada nodo se visita despues
    // de sus hijos, asi que sus operandos ya estan en la pila (igual que
    // evaluar notacion polaca inversa).
    ss_number evaluate(const CellLookup& lookup) {
        if (!m_pRoot)
            throw FormulaError("Formula vacia");

        Vector<ss_number> stack;
        auto pop = [&]() { return stack.pop_back().getValue(); };

        for (auto&& node : this->postOrder()) {
            const Token& t = node.getValue();
            switch (t.kind) {
                case Token::Kind::Number:  stack.pushBack(t.number, 0);             break;
                case Token::Kind::CellRef: stack.pushBack(lookup(t.row, t.col), 0); break;
                case Token::Kind::Negate:  stack.pushBack(-pop(), 0);               break;
                case Token::Kind::BinaryOp: {
                    ss_number b = pop();       // derecho (se apilo al final)
                    ss_number a = pop();       // izquierdo
                    try {
                        // Despacho por indice: el nodo guarda que funcion aplicar.
                        stack.pushBack(Operations[t.op](a, b), 0);
                    } catch (FormulaError& e) {
                        if (e.pos == ss_string::npos)
                            e.pos = ss_index(node.getRef());   // ubica el error en el operador
                        throw;
                    }
                    break;
                }
            }
        }
        return pop();
    }

    // Celdas que aparecen en la formula (con repeticiones), en preorden.
    // Es lo que se usara para armar las listas de dependencias.
    std::vector<std::pair<ss_index, ss_index>> references() {
        std::vector<std::pair<ss_index, ss_index>> refs;
        for (auto&& node : this->preOrder())
            if (node.getValue().kind == Token::Kind::CellRef)
                refs.emplace_back(node.getValue().row, node.getValue().col);
        return refs;
    }

    // Reconstruye la formula en infijo con todos los parentesis, recorriendo
    // en INORDEN (izquierdo, raiz, derecho). Util para ver como se agrupo.
    ss_string toInfix() const { return infix(m_pRoot); }

private:

    static ss_string infix(const Node* n) {
        if (!n) return "";
        const Token& t = n->getValue();
        switch (t.kind) {
            case Token::Kind::Number:
            case Token::Kind::CellRef:  return t.toString();
            case Token::Kind::Negate:   return "-" + infix(n->getLeft());
            case Token::Kind::BinaryOp: return "(" + infix(n->getLeft()) + " " + t.symbol() + " " + infix(n->getRight()) + ")";
        }
        return "?";
    }

    // ------------------------------------------------------------------
    // Parser de descenso recursivo. Gramatica (de menor a mayor precedencia):
    //
    //   formula := ['='] expr FIN
    //   expr    := term   (('+' | '-') term)*       asociativo a la izquierda
    //   term    := unary  (('*' | '/') unary)*      asociativo a la izquierda
    //   unary   := ('-' | '+') unary | primary
    //   primary := NUMERO | CELDA | '(' expr ')'
    //
    // Cada regla devuelve el subarbol que reconocio. La precedencia sale de
    // la propia gramatica: '*' queda mas abajo en el arbol que '+', por eso
    // se evalua antes.
    // ------------------------------------------------------------------
    class Parser {
        const ss_string& m_text;
        ss_index        m_pos = 0;

    public:
        explicit Parser(const ss_string& text) : m_text(text) {}

        Node* parseFormula() {
            skipSpaces();
            if (peek() == '=') { ++m_pos; }

            skipSpaces();
            if (atEnd()) throw FormulaError("Formula vacia", m_pos);

            Node* root = parseExpr();
            skipSpaces();
            if (!atEnd()) {
                destroy(root);
                throw FormulaError(ss_string("Caracter inesperado '") + peek() + "'", m_pos);
            }
            return root;
        }

    private:
        bool atEnd() const { return m_pos >= m_text.size(); }
        ss_char peek()  const { return atEnd() ? '\0' : m_text[m_pos]; }

        void skipSpaces() {
            while (!atEnd() && std::isspace((ss_uchar)m_text[m_pos])) ++m_pos;
        }

        static Node* makeNode(const Token& t, ss_index pos, Node* left = nullptr, Node* right = nullptr) {
            Node* n = new Node(t, Ref(pos));
            n->setLeft(left);
            n->setRight(right);
            return n;
        }

        // Libera un subarbol parcial cuando hay error a mitad del parseo.
        static void destroy(Node* n) {
            if (!n) return;
            destroy(n->getLeft());
            destroy(n->getRight());
            delete n;
        }

        // Ejecuta una regla; si falla, libera 'pending' antes de propagar.
        template <typename Rule>
        Node* parseOrFree(Rule rule, Node* pending) {
            try { return (this->*rule)(); }
            catch (...) { destroy(pending); throw; }
        }

        // Patron comun de expr y term: operando (OP operando)*, donde OP es
        // una de las dos operaciones permitidas en ese nivel de precedencia.
        // El simbolo leido se traduce a su indice en Operations[] y ese
        // indice es lo que se guarda en el nodo.
        Node* parseBinaryLevel(Node* (Parser::*operand)(), ss_index opA, ss_index opB) {
            Node* left = (this->*operand)();
            while (true) {
                skipSpaces();
                ss_index index = OpIndexOf(peek());
                if (index != opA && index != opB) return left;
                ss_index opPos = m_pos++;
                Node* right = parseOrFree(operand, left);
                left = makeNode(Token::Op(index), opPos, left, right);  // (left op right)
            }
        }

        // expr := term (('+' | '-') term)*
        Node* parseExpr() { return parseBinaryLevel(&Parser::parseTerm, OP_ADD, OP_SUB); }

        // term := unary (('*' | '/') unary)*
        Node* parseTerm() { return parseBinaryLevel(&Parser::parseUnary, OP_MUL, OP_DIV); }

        // unary := ('-' | '+') unary | primary
        Node* parseUnary() {
            skipSpaces();
            if (peek() == '-') {
                ss_index opPos = m_pos++;
                return makeNode(Token::Neg(), opPos, parseUnary());
            }
            if (peek() == '+') {            // '+' unario: no hace nada
                ++m_pos;
                return parseUnary();
            }
            return parsePrimary();
        }

        // primary := NUMERO | CELDA | '(' expr ')'
        Node* parsePrimary() {
            skipSpaces();
            ss_index start = m_pos;
            ss_char c = peek();

            if (atEnd())
                throw FormulaError("Falta un operando al final", m_pos);

            if (c == '(') {
                ++m_pos;
                Node* inner = parseExpr();
                skipSpaces();
                if (peek() != ')') {
                    destroy(inner);
                    throw FormulaError("Falta ')'", m_pos);
                }
                ++m_pos;
                return inner;   // los parentesis solo agrupan: no generan nodo
            }

            if (std::isdigit((ss_uchar)c) || c == '.')
                return makeNode(Token::Num(readNumber()), start);

            if (std::isalpha((ss_uchar)c))
                return readCell(start);

            throw FormulaError(ss_string("Caracter inesperado '") + c + "'", m_pos);
        }

        ss_number readNumber() {
            ss_index start = m_pos;
            bool dot = false;
            while (!atEnd() && (std::isdigit((ss_uchar)peek()) || (peek() == '.' && !dot))) {
                if (peek() == '.') dot = true;
                ++m_pos;
            }
            ss_string s = m_text.substr(start, m_pos - start);
            if (s == ".") throw FormulaError("Numero invalido", start);
            return std::stod(s);
        }

        // CELDA := LETRA DIGITO+    (A1, b8, J10 ...)
        Node* readCell(ss_index start) {
            ss_index col = std::toupper((ss_uchar)peek()) - 'A';
            ++m_pos;
            if (!std::isdigit((ss_uchar)peek()))
                throw FormulaError("Referencia invalida: se esperaba un numero de fila", m_pos);

            ss_index row = 0;
            while (std::isdigit((ss_uchar)peek())) {
                row = row * 10 + (peek() - '0');
                ++m_pos;
                if (row > 1000000) throw FormulaError("Fila demasiado grande", start);
            }
            if (row == 0) throw FormulaError("Las filas empiezan en 1", start);
            return makeNode(Token::Cell(row - 1, col), start);
        }
    };
};

#endif // __EXPRESSIONTREE_H__
