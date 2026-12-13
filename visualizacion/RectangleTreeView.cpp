#include "RectangleTreeView.h"
#include "TreeLayout.h"
#include <vtkActor.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkCamera.h>
#include <vtkLineSource.h>
#include <vtkNew.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkVertexGlyphFilter.h>
#include <algorithm>
#include <numeric>

namespace {

struct Color { double r, g, b; };

constexpr Color palette[] = {
    {0.19, 0.34, 0.59}, {0.08, 0.43, 0.39}, {0.60, 0.22, 0.28},
    {0.43, 0.26, 0.58}, {0.43, 0.35, 0.14}
};
constexpr Color ink{0.14, 0.18, 0.25};
constexpr Color queryColor{0.62, 0.31, 0.02};
constexpr Color matchColor{0.03, 0.53, 0.25};

Color pageColor(size_t page) {
    return palette[page % (sizeof(palette) / sizeof(palette[0]))];
}

void drawGeometry(vtkRenderer& renderer, vtkAlgorithmOutput* geometry, Color color, float width) {
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(geometry);
    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(color.r, color.g, color.b);
    actor->GetProperty()->SetLineWidth(width);
    actor->GetProperty()->SetPointSize(8);
    actor->GetProperty()->LightingOff();
    renderer.AddActor(actor);
}

void shape(vtkRenderer& renderer, const Rectangle& bounds, double z, Color color, float width) {
    vtkNew<vtkPoints> points;
    points->SetDataTypeToDouble();
    points->InsertNextPoint(bounds.xMin, bounds.yMin, z);
    const bool point = bounds.xMin == bounds.xMax && bounds.yMin == bounds.yMax;
    const bool segment = bounds.xMin == bounds.xMax || bounds.yMin == bounds.yMax;
    if (point) {
        vtkNew<vtkPolyData> geometry;
        geometry->SetPoints(points);
        vtkNew<vtkVertexGlyphFilter> vertex;
        vertex->SetInputData(geometry);
        drawGeometry(renderer, vertex->GetOutputPort(), color, width);
        return;
    }

    if (!segment)
        points->InsertNextPoint(bounds.xMax, bounds.yMin, z);
    points->InsertNextPoint(bounds.xMax, bounds.yMax, z);
    if (!segment) {
        points->InsertNextPoint(bounds.xMin, bounds.yMax, z);
        points->InsertNextPoint(bounds.xMin, bounds.yMin, z);
    }
    vtkNew<vtkLineSource> line;
    line->SetPoints(points);
    drawGeometry(renderer, line->GetOutputPort(), color, width);
}

void edge(vtkRenderer& renderer, const TreePagePosition& from, const TreePagePosition& to) {
    vtkNew<vtkLineSource> line;
    line->SetPoint1(from.x, from.y - treePageHeight / 2, 0);
    line->SetPoint2(to.x, to.y + treePageHeight / 2, 0);
    drawGeometry(renderer, line->GetOutputPort(), ink, 1);
}

void label(vtkRenderer& renderer, const std::string& text, double x, double y, double z,
           Color color) {
    vtkNew<vtkBillboardTextActor3D> actor;
    actor->SetInput(text.c_str());
    actor->SetPosition(x, y, z);
    auto* style = actor->GetTextProperty();
    style->SetColor(color.r, color.g, color.b);
    style->SetFontSize(15);
    style->SetJustificationToCentered();
    style->SetVerticalJustificationToCentered();
    renderer.AddActor(actor);
}

void caption(vtkRenderer& renderer, const std::string& text, double y, int size) {
    vtkNew<vtkTextActor> actor;
    actor->SetInput(text.c_str());
    actor->GetPositionCoordinate()->SetCoordinateSystemToNormalizedViewport();
    actor->SetPosition(0.035, y);
    auto* style = actor->GetTextProperty();
    style->SetColor(ink.r, ink.g, ink.b);
    style->SetFontSize(size);
    renderer.AddViewProp(actor);
}

bool matched(const RectangleTreeFrame& frame, const RectangleTreeSnapshot::Entry& entry) {
    for (const auto& match : frame.matches)
        if (match.ref == entry.ref && match.bounds == entry.bounds)
            return true;
    return false;
}

} // namespace

RectangleTreeView::RectangleTreeView(vtkRenderer& spatial, vtkRenderer& hierarchy)
    : m_spatial(spatial), m_hierarchy(hierarchy) {
    m_spatial.SetBackground(0.97, 0.97, 0.94);
    m_hierarchy.SetBackground(0.92, 0.95, 0.97);
    m_spatial.GetActiveCamera()->ParallelProjectionOn();
    m_hierarchy.GetActiveCamera()->ParallelProjectionOn();
}

void RectangleTreeView::draw(const RectangleTreeFrame& frame, const std::string& progress) {
    m_spatial.RemoveAllViewProps();
    m_hierarchy.RemoveAllViewProps();

    const auto positions = layoutTree(frame.tree);
    for (size_t i = 0; i < frame.tree.pages.size(); ++i) {
        const auto& page = frame.tree.pages[i];
        const auto& position = positions[i];
        const auto color = pageColor(i);
        const bool visited = std::find(frame.visited.begin(), frame.visited.end(), i)
            != frame.visited.end();
        const double depth = page.depth;
        shape(m_spatial, page.bounds, -0.01 + depth * 0.001, color, 1);
        const Rectangle box{position.x - position.width / 2, position.y - treePageHeight / 2,
                            position.x + position.width / 2, position.y + treePageHeight / 2};
        shape(m_hierarchy, box, 0.01, color, visited ? 4 : 2);
        std::string title = (page.children.empty() ? "Hoja " : "Rama ") + std::to_string(i);
        for (const auto& entry : page.entries)
            if (entry.ref)
                title += "  " + std::to_string(*entry.ref);
        label(m_hierarchy, title, position.x, position.y, 0.02, color);

        for (const auto child : page.children)
            edge(m_hierarchy, position, positions[child]);

        for (size_t j = 0; j < page.entries.size(); ++j) {
            const auto& entry = page.entries[j];
            if (!entry.ref)
                continue;
            const auto& rect = entry.bounds;
            const Color recordColor = matched(frame, entry) ? matchColor : color;
            shape(m_spatial, rect, 0.01, recordColor, 2);
            std::string refs = std::to_string(*entry.ref);
            for (size_t k = 0; k < page.entries.size(); ++k) {
                const auto& other = page.entries[k];
                if (k == j || other.bounds != rect)
                    continue;
                if (k < j) {
                    refs.clear();
                    break;
                }
                refs += ", " + std::to_string(*other.ref);
            }
            if (!refs.empty())
                label(m_spatial, refs, std::midpoint(rect.xMin, rect.xMax),
                      std::midpoint(rect.yMin, rect.yMax), 0.02, recordColor);
        }
    }

    if (frame.region)
        shape(m_spatial, *frame.region, 0.03, queryColor, 3);
    m_spatial.ResetCamera();
    m_hierarchy.ResetCamera();
    caption(m_spatial, progress + "  |  " + frame.title, 0.93, 19);
    caption(m_spatial, "Flechas: cambiar paso    R: volver al inicio", 0.03, 15);
    caption(m_hierarchy, "Jerarquia de paginas", 0.93, 19);
    if (frame.region) {
        caption(m_hierarchy, "Naranja: consulta    Verde: coincidencias (" +
                std::to_string(frame.matches.size()) + ")", 0.03, 15);
        caption(m_hierarchy, "Borde grueso: pagina visitada", 0.08, 15);
    }
    if (frame.tree.pages.empty())
        caption(m_spatial, "Arbol vacio", 0.48, 20);
}
