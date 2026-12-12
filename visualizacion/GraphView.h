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

class GraphView {
    vtkRenderer& renderer;
    vtkNew<vtkTextActor> heading;
    vtkNew<vtkTextActor> endpoints;
    vtkNew<vtkTextActor> progress;
    vtkNew<vtkTextActor> controls;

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
        renderer.ResetCamera(bounds);
        auto* camera = renderer.GetActiveCamera();
        camera->ParallelProjectionOn();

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
        actor->SetPosition(x, y, z);
        auto* style = actor->GetTextProperty();
        style->SetColor(0.16, 0.13, 0.10);
        style->SetFontSize(size);
        style->SetJustificationToCentered();
        style->SetVerticalJustificationToCentered();
        renderer.AddActor(actor);
    }

public:
    std::map<Ref, vtkSmartPointer<vtkActor>> vertices;
    std::map<std::pair<Ref, Ref>, vtkSmartPointer<vtkActor>> edges;
    GraphView(vtkRenderer& target, vtkRenderer& footer) : renderer(target) {
        footer.SetBackground(0.92, 0.89, 0.82);
        addFooterText(footer, *heading, 109, 22);
        addFooterText(footer, *endpoints, 78, 18);
        addFooterText(footer, *progress, 48, 18);
        addFooterText(footer, *controls, 18, 16);
        heading->SetInput("A*  |  Distancia Manhattan");
        heading->GetTextProperty()->BoldOn();
        controls->SetInput("Espacio Iniciar/pausar    Flechas Pasos    R Reiniciar    +/- Velocidad    Clic Elegir    Arrastrar Rotar");
    }

    void showStatus(const std::string& route, const std::string& detail) {
        endpoints->SetInput(route.c_str());
        progress->SetInput(detail.c_str());
    }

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
