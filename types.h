#ifndef __TYPES_H__
#define __TYPES_H__

#include <cstddef>     // std::size_t
#include <string>      // std::basic_string
#include <sstream>     // std::basic_ostringstream
#include <fstream>     // std::basic_ifstream, std::basic_ofstream
#include <type_traits> // std::make_unsigned_t

using TX    = int;
using Ref   = long long;
using TID   = unsigned long long;
using MerkleHash = std::size_t; // mismo tipo que devuelve std::hash

// Crear el tipo CW como char si estamos en architectura de 16 bits
// pero como wchar_t si estamos en 32 o 64 bits. Esto permite que el mismo
// codigo compile en ambas arquitecturas y que el tipo CW sea lo suficientemente grande para contener cualquier caracter de cualquier idioma (unicode).
#if defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86)
using CW = wchar_t;
#else
using  CW = char;
#endif

// ----------------------------- Spreadsheet --------------------------------
// Tipos usados por la hoja de calculo (Spreadsheet, Cell, ExpressionTree).
using ss_number        = double;                               // valor numerico de una celda / formula
using ss_char          = char;                                 // caracter del texto de celdas y formulas
using ss_uchar         = std::make_unsigned_t<ss_char>;        // para <cctype> (isdigit, isalpha ...)
using ss_string        = std::basic_string<ss_char>;           // texto de celdas, formulas y mensajes
using ss_stringstream  = std::basic_ostringstream<ss_char>;    // formateo de numeros a texto
using ss_istream       = std::basic_istream<ss_char>;          // entrada (archivo, consola ...)
using ss_ostream       = std::basic_ostream<ss_char>;          // salida (archivo, consola ...)
using ss_ifstream      = std::basic_ifstream<ss_char>;         // archivo de lectura
using ss_ofstream      = std::basic_ofstream<ss_char>;         // archivo de escritura
using ss_index         = std::size_t;                          // fila, columna y posicion en el texto
using ss_width         = int;                                  // anchos de columna y precision al imprimir
using ss_cell_id       = ss_index;                             // fila * COLS + col

#endif // __TYPES_H__