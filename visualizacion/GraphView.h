/** @file GraphView.h
 * @brief Renderizado VTK del grafo y del estado de la búsqueda de caminos.
 */
#pragma once

#include "GraphSnapshot.h"
#include <vtkActor.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkCamera.h>
#include <vtkLineSource.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <vtkSphereSource.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <algorithm>
#include <sstream>

/// @brief Dibuja un GraphSnapshot y expone sus actores para seleccionar y resaltar el recorrido.
class GraphView {
    vtkRenderer& renderer;
    vtkNew<vtkTextActor> heading;
    vtkNew<vtkTextActor> endpoints;
    vtkNew<vtkTextActor> progress;
    vtkNew<vtkTextActor> controls;
    vtkNew<vtkTextActor> scenarios;

    static void addFooterText(vtkRenderer& footer, vtkTextActor& text, int y, int size) {
        text.SetPosition(24, y);
        text.GetTextProperty()->SetFontSize(size);
        text.GetTextProperty()->SetColor(0.16, 0.22, 0.25);
        text.PickableOff();
        footer.AddViewProp(&text);
    }

    void fitCamera() {
        double bounds[6];
        renderer.ComputeVisiblePropBounds(bounds);
        auto* camera = renderer.GetActiveCamera();
        camera->SetPosition(0, 0, 1);
        camera->SetFocalPoint(0, 0, 0);
        camera->SetViewUp(0, 1, 0);
        camera->ParallelProjectionOn();
        renderer.ResetCamera(bounds);

        const int* size = renderer.GetSize();
        constexpr double margin = 20;
        const double width = size[0];
        const double height = size[1];
        if (width <= 2 * margin || height <= 2 * margin)
            return;

        const double unitsPerPixel = std::max(
            (bounds[1] - bounds[0]) / (width - 2 * margin),
            (bounds[3] - bounds[2]) / (height - 2 * margin));
        camera->SetParallelScale(unitsPerPixel * height / 2);
    }

    void label(const std::string& text, double x, double y, double z, int size) {
        vtkNew<vtkBillboardTextActor3D> actor;
        actor->SetInput(text.c_str());
        actor->PickableOff();
        actor->SetPosition(x, y, z);
        auto* style = actor->GetTextProperty();
        style->SetColor(0.16, 0.13, 0.10);
        style->SetFontSize(size);
        style->SetJustificationToCentered();
        style->SetVerticalJustificationToCentered();
        renderer.AddActor(actor);
    }

public:
    std::map<Ref, vtkSmartPointer<vtkActor>> vertices; ///< Actores por identificador de vértice.
    std::map<std::pair<Ref, Ref>, vtkSmartPointer<vtkActor>> edges; ///< Actores por par ordenado de extremos.

    /**
     * @brief Prepara los textos del pie para mostrar el escenario y los controles.
     * @param target Renderizador que recibe los actores del grafo.
     * @param footer Renderizador del pie de la ventana.
     */
    GraphView(vtkRenderer& target, vtkRenderer& footer) : renderer(target) {
        footer.SetBackground(0.92, 0.89, 0.82);
        addFooterText(footer, *heading, 122, 20);
        addFooterText(footer, *endpoints, 96, 17);
        addFooterText(footer, *progress, 71, 17);
        addFooterText(footer, *scenarios, 44, 16);
        addFooterText(footer, *controls, 19, 16);
        heading->GetTextProperty()->BoldOn();
        scenarios->SetInput("1 Cuadricula    2 Copia modificada    3 Bosque de Prim    4 Linea    5 Mapa");
        controls->SetInput("Espacio Iniciar/pausar    Flechas Pasos    R Reiniciar    +/- Velocidad    Clic Elegir    Arrastrar Rotar");
    }

    /// @brief Actualiza el título del escenario. @param description Título que se muestra.
    void showScenario(const std::string& description) {
        heading->SetInput(description.c_str());
    }

    /**
     * @brief Actualiza el estado de la búsqueda en el pie.
     * @param route Texto con los extremos de la consulta.
     * @param detail Texto con el progreso o el resultado.
     */
    void showStatus(const std::string& route, const std::string& detail) {
        endpoints->SetInput(route.c_str());
        progress->SetInput(detail.c_str());
    }

    /**
     * @brief Sustituye los actores del grafo y reajusta la cámara a sus límites.
     * @param graph Copia a representar.
     * @param compact Activa una geometría más simple y omite etiquetas y pesos.
     */
    void draw(const GraphSnapshot& graph, bool compact = false) {
        renderer.RemoveAllViewProps();
        vertices.clear();
        edges.clear();
        for (const auto& edge : graph.edges) {
            const auto& a = graph.vertices.at(edge.from);
            const auto& b = graph.vertices.at(edge.to);
            vtkNew<vtkLineSource> line;
            line->SetPoint1(a.x, a.y, 0);
            line->SetPoint2(b.x, b.y, 0);
            vtkNew<vtkPolyDataMapper> mapper;
            mapper->SetInputConnection(line->GetOutputPort());
            auto actor = vtkSmartPointer<vtkActor>::New();
            actor->SetMapper(mapper);
            actor->PickableOff();
            actor->GetProperty()->SetLineWidth(compact ? 1 : 3);
            renderer.AddActor(actor);
            edges.emplace(std::pair{edge.from, edge.to}, actor);
            if (!compact) {
                std::ostringstream weight;
                weight << edge.weight;
                label(weight.str(), (a.x + b.x) / 2 + 0.18, (a.y + b.y) / 2 + 0.18, 0.05, 15);
            }
        }
        vtkNew<vtkSphereSource> sphere;
        sphere->SetRadius(compact ? 0.29 : 0.24);
        sphere->SetThetaResolution(compact ? 10 : 32);
        sphere->SetPhiResolution(compact ? 8 : 32);
        vtkNew<vtkPolyDataMapper> vertexMapper;
        vertexMapper->SetInputConnection(sphere->GetOutputPort());
        for (const auto& [id, vertex] : graph.vertices) {
            auto actor = vtkSmartPointer<vtkActor>::New();
            actor->SetMapper(vertexMapper);
            actor->SetPosition(vertex.x, vertex.y, 0);
            renderer.AddActor(actor);
            vertices.emplace(id, actor);
            if (!compact)
                label(vertex.label, vertex.x, vertex.y, 0.25, 18);
        }
        fitCamera();
    }
};
