/**
 * @file Rectangle.h
 * @brief Geometría bidimensional del R-tree.
 */
#pragma once

#include <cmath>
#include "../../../../types.h"

/**
 * @brief Rectángulo cerrado con lados paralelos a los ejes.
 *
 * Las coordenadas se indican en el orden (xMin, yMin, xMax, yMax).
 * Se admiten puntos y segmentos. Los límites invertidos se conservan
 * para que valid() permita detectar el error antes de insertar.
 */
struct Rectangle {
    Coord xMin = 0;
    Coord yMin = 0;
    Coord xMax = 0;
    Coord yMax = 0;

    /// @brief Compara las cuatro coordenadas de forma exacta.
    bool operator==(const Rectangle& other) const = default;

    /// @brief Comprueba que los extremos sean finitos y estén ordenados.
    bool valid() const {
        return std::isfinite(xMin) && std::isfinite(yMin)
            && std::isfinite(xMax) && std::isfinite(yMax)
            && xMin <= xMax && yMin <= yMax;
    }

    /// @brief Área del rectángulo, o -1 si es inválido.
    Area area() const {
        if (!valid())
            return -1;
        if (xMin == xMax || yMin == yMax)
            return 0;
        return (xMax - xMin) * (yMax - yMin);
    }

    /// @brief Indica si ambos son válidos y este contiene al otro, incluidos los bordes.
    bool contains(const Rectangle& other) const {
        return valid() && other.valid()
            && xMin <= other.xMin && yMin <= other.yMin
            && xMax >= other.xMax && yMax >= other.yMax;
    }

    /// @brief Dos rectángulos válidos se intersectan si comparten al menos un punto.
    bool intersects(const Rectangle& other) const {
        return valid() && other.valid()
            && xMin <= other.xMax && xMax >= other.xMin
            && yMin <= other.yMax && yMax >= other.yMin;
    }

    /// @brief Envolvente mínima de ambos. Si algún operando es inválido, lo devuelve.
    Rectangle merged(const Rectangle& other) const {
        if (!valid())
            return *this;
        if (!other.valid())
            return other;

        return {
            xMin < other.xMin ? xMin : other.xMin,
            yMin < other.yMin ? yMin : other.yMin,
            xMax > other.xMax ? xMax : other.xMax,
            yMax > other.yMax ? yMax : other.yMax
        };
    }

    /// @brief Área adicional para incluir al otro, o -1 si algún operando es inválido.
    Area enlargement(const Rectangle& other) const {
        const Rectangle bounds = merged(other);
        if (!bounds.valid())
            return -1;
        if (bounds == *this)
            return 0;
        return bounds.area() - area();
    }
};
