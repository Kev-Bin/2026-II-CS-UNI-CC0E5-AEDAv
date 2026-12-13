/** @file TreeView.h
 * @brief Renderizado VTK de páginas, búsquedas y rebalanceos de árboles B.
 */
#pragma once

#include "TreeLayout.h"
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <vtkTextActor.h>
#include <array>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

inline constexpr ViewRatio treeHeaderStart = 0.91;
inline constexpr Pixel treeTabLeft = 16;
inline constexpr Pixel treeTabWidth = 112;

/// @brief Datos de una escena del árbol. Todos los vectores comparten el índice de página.
struct TreeFrame {
    std::string operation; ///< Descripción del estado u operación.
    std::vector<TreePagePosition> positions; ///< Centros y anchos calculados por layoutTree().
    std::vector<std::vector<std::string>> keys; ///< Etiquetas de las celdas por página.
    std::vector<std::vector<PageIndex>> children; ///< Hijos por página.
    std::vector<std::optional<PageIndex>> nextLeaves; ///< Enlaces entre hojas cuando existen.
};

/// @brief Presenta el árbol y permite identificar la celda elegida con el ratón.
class TreeView {
    vtkRenderer& renderer;
    vtkSmartPointer<vtkTextActor> heading;
    vtkSmartPointer<vtkTextActor> entry;
    vtkSmartPointer<vtkTextActor> selectionLabel;
    vtkSmartPointer<vtkTextActor> notice;
    std::array<vtkSmartPointer<vtkTextActor>, 3> tabs;
    std::map<const vtkActor*, std::pair<PageIndex, EntryIndex>> cells;

public:
    /**
     * @brief Configura la escena, las pestañas y el panel de información.
     * @param renderer Renderizador del árbol.
     * @param header Renderizador de las pestañas.
     * @param footer Renderizador del panel inferior.
     */
    TreeView(vtkRenderer& renderer, vtkRenderer& header, vtkRenderer& footer);
    /// @brief Ajusta la cámara a las páginas. @param frame Escena que define los límites.
    void fit(const TreeFrame& frame);
    /**
     * @brief Redibuja páginas, enlaces y celdas resaltadas.
     * @param frame Escena a representar.
     * @param selection Celda seleccionada como par (página, ranura), si existe.
     * @param visited Páginas visitadas en orden de búsqueda hasta este paso.
     * @param match Celda coincidente como par (página, ranura), si existe.
     * @param affected Páginas afectadas por la reparación que se muestra.
     */
    void draw(const TreeFrame& frame,
              std::optional<std::pair<PageIndex, EntryIndex>> selection,
              std::span<const PageIndex> visited,
              std::optional<std::pair<PageIndex, EntryIndex>> match,
              std::span<const PageIndex> affected = {});
    /**
     * @brief Actualiza los textos del panel inferior.
     * @param title Título de la operación.
     * @param input Texto de la entrada actual.
     * @param selected Texto de la celda seleccionada.
     * @param message Mensaje de estado.
     */
    void showPanel(const std::string& title, const std::string& input,
                   const std::string& selected, const std::string& message);
    /**
     * @brief Identifica la celda dibujada en una posición de la ventana.
     * @param x Coordenada horizontal del evento VTK en píxeles.
     * @param y Coordenada vertical del evento VTK en píxeles.
     * @return Par (página, ranura) si se eligió una celda.
     */
    std::optional<std::pair<PageIndex, EntryIndex>> pick(Pixel x, Pixel y);
    /// @brief Resalta la pestaña activa. @param active Índice de la pestaña, de 0 a 2.
    void showActiveTab(TabIndex active);
};
