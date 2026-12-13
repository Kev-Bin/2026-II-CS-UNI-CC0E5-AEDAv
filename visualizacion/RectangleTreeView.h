/** @file RectangleTreeView.h
 * @brief Renderizado VTK del espacio y la jerarquía de un R-tree.
 */
#pragma once

#include <optional>
#include <string>
#include <vector>
#include "../containers/containers/Trees/RectangleTree/RectangleTreeSnapshot.h"

class vtkObject;
class vtkRenderer;

/// @brief Estado del R-tree y datos opcionales de una consulta espacial.
struct RectangleTreeFrame {
    RectangleTreeSnapshot tree; ///< Copia de las páginas que se dibujan.
    std::string title; ///< Texto del paso actual.
    std::optional<Rectangle> region; ///< Región de búsqueda, si el paso incluye una consulta.
    std::vector<RectangleTreeSnapshot::Entry> matches; ///< Registros que intersectan la región.
    std::vector<PageIndex> visited; ///< Páginas visitadas como índices de @c tree.pages.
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
    ~RectangleTreeView();

    RectangleTreeView(const RectangleTreeView&) = delete;
    RectangleTreeView& operator=(const RectangleTreeView&) = delete;
    /**
     * @brief Redibuja los dos paneles para un paso de la demostración.
     * @param frame Estado del árbol y de la consulta, si existe.
     * @param context Modo actual y posición en la demo o cantidad de registros.
     * @param controls Atajos disponibles en el modo actual.
     * @param entry Entrada que se está editando, si existe.
     */
    void draw(const RectangleTreeFrame& frame, const std::string& context,
              const std::string& controls, const std::string& entry);

private:
    void scaleLabels(vtkObject* caller, EventId event, void* data);

    vtkRenderer& m_spatial;
    vtkRenderer& m_hierarchy;
    ViewScale m_spatialFitScale = 1;
    ViewScale m_hierarchyFitScale = 1;
    ObserverId m_spatialRenderObserver;
    ObserverId m_hierarchyRenderObserver;
};
