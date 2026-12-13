/** @file RectangleTreeView.h
 * @brief Renderizado VTK del espacio y la jerarquía de un R-tree.
 */
#pragma once

#include <optional>
#include <string>
#include <vector>
#include "../containers/containers/Trees/RectangleTree/RectangleTreeSnapshot.h"

class vtkRenderer;

/// @brief Estado del R-tree y datos opcionales de una consulta espacial.
struct RectangleTreeFrame {
    RectangleTreeSnapshot tree; ///< Copia de las páginas que se dibujan.
    std::string title; ///< Texto del paso actual.
    std::optional<Rectangle> region; ///< Región de búsqueda, si el paso incluye una consulta.
    std::vector<RectangleTreeSnapshot::Entry> matches; ///< Registros que intersectan la región.
    std::vector<size_t> visited; ///< Páginas visitadas como índices de @c tree.pages.
};

/// @brief Muestra las envolventes espaciales junto con la jerarquía de páginas del mismo estado.
class RectangleTreeView {
public:
    /**
     * @brief Configura los dos paneles de la vista.
     * @param spatial Renderizador para rectángulos y regiones de consulta.
     * @param hierarchy Renderizador para el árbol de páginas.
     */
    RectangleTreeView(vtkRenderer& spatial, vtkRenderer& hierarchy);
    /**
     * @brief Redibuja los dos paneles para un paso de la demostración.
     * @param frame Estado del árbol y de la consulta, si existe.
     * @param progress Indicador de la posición del paso en la secuencia.
     */
    void draw(const RectangleTreeFrame& frame, const std::string& progress);

private:
    vtkRenderer& m_spatial;
    vtkRenderer& m_hierarchy;
};
