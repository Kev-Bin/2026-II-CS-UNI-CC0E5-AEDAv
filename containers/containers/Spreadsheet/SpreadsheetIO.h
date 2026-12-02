#ifndef __SPREADSHEETIO_H__
#define __SPREADSHEETIO_H__

#include <vector>
#include "Spreadsheet.h"
#include "../../../types.h"

// ---------------------------------------------------------------------------
// Persistencia de la hoja con forma de CSV.
//
//   operator<< escribe una linea por fila y, en cada una, el contenido de
//              todas las columnas separado por comas. Se escribe lo que tecleo
//              el usuario (raw), asi las formulas se conservan:
//
//                  5,,=A1*2,,,,,,,      A1 = 5   C1 = =A1*2
//                  hola,72,,,,,,,,      A2 = hola   B2 = 72
//
//   operator>> lee hasta ROWS lineas, crea todas las celdas (sin evaluar
//              nada), las marca como sucias y recien al final las evalua
//              todas juntas. Asi no importa el orden: C1 = =A1*2 puede
//              crearse antes que A1.
//
// Si un campo tiene comas o comillas se escribe entre comillas y cada
// comilla se duplica:  hola, "mundo"  ->  "hola, ""mundo"""
// ---------------------------------------------------------------------------

namespace SpreadsheetIO {

constexpr ss_char SEPARATOR = ',';
constexpr ss_char QUOTE     = '"';

// Escribe un campo, entre comillas solo si hace falta.
inline void WriteField(ss_ostream &os, const ss_string &field) {
    if (field.find_first_of(ss_string{SEPARATOR, QUOTE}) == ss_string::npos) {
        os << field;
        return;
    }
    os << QUOTE;
    for (ss_char ch : field) {
        if (ch == QUOTE) os << QUOTE;       // '"' -> '""'
        os << ch;
    }
    os << QUOTE;
}

// Divide una linea en sus campos. Devuelve false si quedan comillas sin cerrar.
inline bool SplitLine(const ss_string &line, std::vector<ss_string> &fields) {
    fields.assign(1, ss_string{});
    bool quoted = false;
    for (ss_index i = 0; i < line.size(); ++i) {
        ss_char ch = line[i];
        if (quoted) {
            if (ch != QUOTE)
                fields.back() += ch;
            else if (i + 1 < line.size() && line[i + 1] == QUOTE) {
                fields.back() += QUOTE;     // '""' -> '"'
                ++i;
            } else
                quoted = false;
        } else if (ch == QUOTE) {
            quoted = true;
        } else if (ch == SEPARATOR) {
            fields.emplace_back();
        } else {
            fields.back() += ch;
        }
    }
    return !quoted;
}

} // namespace SpreadsheetIO

// Escribe la hoja: ROWS lineas de COLS campos cada una.
template <ss_index ROWS, ss_index COLS>
ss_ostream &operator<<(ss_ostream &os, const Spreadsheet<ROWS, COLS> &sheet) {
    for (ss_index r = 0; r < ROWS; ++r) {
        for (ss_index c = 0; c < COLS; ++c) {
            if (c) os << SpreadsheetIO::SEPARATOR;
            if (const Cell *cell = sheet.Get(r, c))
                SpreadsheetIO::WriteField(os, cell->raw);
        }
        os << '\n';
    }
    return os;
}

// Lee una hoja y reemplaza el contenido actual.
//   - Lee como maximo ROWS lineas; si hay menos, las filas que faltan
//     quedan vacias (igual con los campos que falten en una linea).
//   - Si no hay nada que leer, una linea tiene comillas sin cerrar o un dato
//     cae fuera de las COLS columnas, marca el stream con failbit y la hoja
//     NO se modifica.
template <ss_index ROWS, ss_index COLS>
ss_istream &operator>>(ss_istream &is, Spreadsheet<ROWS, COLS> &sheet) {
    // 1. Leer y validar todo antes de tocar la hoja.
    std::vector<std::vector<ss_string>> rows;
    ss_string line;
    while (rows.size() < ROWS && std::getline(is, line)) {
        if (!line.empty() && line.back() == '\r')     // archivo con fin de linea de Windows
            line.pop_back();

        std::vector<ss_string> fields;
        bool ok = SpreadsheetIO::SplitLine(line, fields);
        for (ss_index c = COLS; ok && c < fields.size(); ++c)
            ok = fields[c].empty();                   // columnas de mas solo si estan vacias
        if (!ok) {
            is.setstate(std::ios::failbit);
            return is;
        }
        rows.push_back(fields);
    }
    if (rows.empty())
        return is;                                    // getline ya marco failbit
    if (is.eof())
        is.clear(std::ios::eofbit);                   // menos de ROWS lineas: no es un error

    // 2. Crear todas las celdas sin evaluar ninguna y marcarlas como sucias.
    sheet.Clear();
    std::vector<ss_cell_id> dirty;
    for (ss_index r = 0; r < rows.size(); ++r)
        for (ss_index c = 0; c < COLS && c < rows[r].size(); ++c)
            if (!rows[r][c].empty()) {
                sheet.Assign(r, c, rows[r][c]);
                dirty.push_back(sheet.IdOf(r, c));
            }

    // 3. Evaluar todas las celdas sucias de una vez.
    sheet.RecalculateCells(dirty);
    return is;
}

#endif // __SPREADSHEETIO_H__
