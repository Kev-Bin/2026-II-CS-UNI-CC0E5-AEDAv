#include "TreeView.h"
#include <vtkActor.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkCamera.h>
#include <vtkLineSource.h>
#include <vtkNew.h>
#include <vtkPlaneSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkPropPicker.h>
#include <vtkProperty.h>
#include <vtkTextProperty.h>
#include <algorithm>

namespace {

vtkSmartPointer<vtkTextActor> footerText(vtkRenderer& footer, Pixel x, Pixel y, FontSize size) {
    auto text = vtkSmartPointer<vtkTextActor>::New();
    text->SetPosition(x, y);
    text->PickableOff();
    auto* style = text->GetTextProperty();
    style->SetFontSize(size);
    style->SetColor(0.16, 0.22, 0.25);
    footer.AddViewProp(text);
    return text;
}

void drawLine(vtkRenderer& renderer, SceneUnit x1, SceneUnit y1, SceneUnit x2, SceneUnit y2,
              bool leafLink = false) {
    vtkNew<vtkLineSource> line;
    line->SetPoint1(x1, y1, 0);
    line->SetPoint2(x2, y2, 0);
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(line->GetOutputPort());
    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper);
    actor->PickableOff();
    if (leafLink)
        actor->GetProperty()->SetColor(0.12, 0.48, 0.37);
    else
        actor->GetProperty()->SetColor(0.29, 0.38, 0.44);
    actor->GetProperty()->SetLineWidth(2.0);
    renderer.AddActor(actor);
}

void drawLeafLink(vtkRenderer& renderer, const TreePagePosition& from,
                  const TreePagePosition& to) {
    const SceneUnit start = from.x + from.width / 2 + 0.05;
    const SceneUnit end = to.x - to.width / 2 - 0.05;
    const SceneUnit length = end - start;
    const SceneUnit tip = std::min(0.12, length / 3);
    for (SceneUnit offset : {0.0, length / 3, 2 * length / 3}) {
        const SceneUnit dash = start + offset;
        drawLine(renderer, dash, from.y, dash + length / 5, from.y, true);
    }
    drawLine(renderer, end - tip, from.y + tip / 2, end, from.y, true);
    drawLine(renderer, end - tip, from.y - tip / 2, end, from.y, true);
}

vtkActor* drawKey(vtkRenderer& renderer, SceneUnit x, SceneUnit y, const std::string& key,
                  const std::array<ColorValue, 3>& color, FontSize fontSize) {
    constexpr SceneUnit halfWidth = treeCellWidth / 2;
    constexpr SceneUnit halfHeight = treePageHeight / 2;
    vtkNew<vtkPlaneSource> cell;
    cell->SetOrigin(x - halfWidth, y - halfHeight, 0);
    cell->SetPoint1(x + halfWidth, y - halfHeight, 0);
    cell->SetPoint2(x - halfWidth, y + halfHeight, 0);
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(cell->GetOutputPort());
    vtkNew<vtkActor> actor;
    actor->SetMapper(mapper);
    auto* property = actor->GetProperty();
    property->LightingOff();
    property->SetColor(color[0], color[1], color[2]);
    property->EdgeVisibilityOn();
    property->SetEdgeColor(0.29, 0.38, 0.44);
    renderer.AddActor(actor);

    vtkNew<vtkBillboardTextActor3D> label;
    label->SetInput(key.c_str());
    label->PickableOff();
    label->SetPosition(x, y, 0.01);
    auto* style = label->GetTextProperty();
    style->SetColor(0.12, 0.18, 0.23);
    style->SetFontSize(fontSize);
    style->SetJustificationToCentered();
    style->SetVerticalJustificationToCentered();
    renderer.AddActor(label);
    return actor.GetPointer();
}

} // namespace

TreeView::TreeView(vtkRenderer& target, vtkRenderer& header, vtkRenderer& footer)
    : renderer(target),
      heading(footerText(footer, 24, 105, 22)),
      entry(footerText(footer, 24, 75, 16)),
      selectionLabel(footerText(footer, 440, 75, 16)),
      notice(footerText(footer, 24, 17, 15)) {
    renderer.SetBackground(0.98, 0.95, 0.88);
    header.SetBackground(0.92, 0.89, 0.82);
    footer.SetBackground(0.92, 0.89, 0.82);
    heading->GetTextProperty()->BoldOn();
    notice->GetTextProperty()->SetColor(0.48, 0.27, 0.12);
    auto shortcuts = footerText(footer, 24, 47, 16);
    shortcuts->SetInput("Enter Insertar    Tab Clave/Ref    B Buscar    Clic Seleccionar    Supr Borrar    Flechas Pasos    R Inicio");
    const std::array labels{"B   F1", "B+   F2", "B*   F3"};
    for (TabIndex i = 0; i < tabs.size(); ++i) {
        tabs[i] = footerText(header, treeTabLeft + 8 + static_cast<Pixel>(i) * treeTabWidth, 12, 19);
        tabs[i]->SetInput(labels[i]);
    }
}

void TreeView::showActiveTab(TabIndex active) {
    for (TabIndex i = 0; i < tabs.size(); ++i) {
        auto* style = tabs[i]->GetTextProperty();
        style->SetBold(i == active);
        style->SetBackgroundColor(0.76, 0.84, 0.86);
        style->SetBackgroundOpacity(i == active ? 1.0 : 0.0);
    }
}

void TreeView::fit(const TreeFrame& frame) {
    SceneUnit bounds[] = {0, 0, 0, 0, -0.1, 0.1};
    for (const auto& page : frame.positions) {
        bounds[0] = std::min(bounds[0], page.x - page.width / 2);
        bounds[1] = std::max(bounds[1], page.x + page.width / 2);
        bounds[2] = std::min(bounds[2], page.y - treePageHeight / 2);
        bounds[3] = std::max(bounds[3], page.y + treePageHeight / 2);
    }

    auto* camera = renderer.GetActiveCamera();
    camera->ParallelProjectionOn();
    renderer.ResetCamera(bounds);
    const Pixel* size = renderer.GetSize();
    if (size[0] <= 48 || size[1] <= 48)
        return;

    constexpr Pixel margin = 24;
    const SceneUnit width = std::max(4.5, bounds[1] - bounds[0]);
    const SceneUnit height = std::max(2.6, bounds[3] - bounds[2]);
    const auto unitsPerPixel = std::max(width / (size[0] - 2 * margin),
                                          height / (size[1] - 2 * margin));
    camera->SetParallelScale(unitsPerPixel * size[1] / 2);
}

void TreeView::draw(const TreeFrame& frame,
                    std::optional<std::pair<PageIndex, EntryIndex>> selection,
                    std::span<const PageIndex> visited,
                    std::optional<std::pair<PageIndex, EntryIndex>> match,
                    std::span<const PageIndex> affected) {
    cells.clear();
    renderer.RemoveAllViewProps();
    const auto pixelsPerUnit = renderer.GetSize()[1] /
        (2 * renderer.GetActiveCamera()->GetParallelScale());
    std::vector<bool> seen(frame.positions.size());
    std::vector<bool> changed(frame.positions.size());
    for (const auto page : visited)
        seen[page] = true;
    for (const auto page : affected)
        changed[page] = true;
    for (PageIndex i = 0; i < frame.positions.size(); ++i) {
        const auto& page = frame.positions[i];
        if (frame.nextLeaves[i])
            drawLeafLink(renderer, page, frame.positions[*frame.nextLeaves[i]]);
        const SceneUnit left = page.x - page.width / 2;
        for (EntryIndex j = 0; j < frame.children[i].size(); ++j) {
            const auto& child = frame.positions[frame.children[i][j]];
            drawLine(renderer, left + j * treeCellWidth, page.y - treePageHeight / 2,
                     child.x, child.y + treePageHeight / 2);
        }
        for (EntryIndex j = 0; j < frame.keys[i].size(); ++j) {
            const std::pair cell{i, j};
            const auto& key = frame.keys[i][j];
            const auto widthLimit = treeCellWidth * pixelsPerUnit * 0.82 / (0.8 * key.size());
            const auto heightLimit = treePageHeight * pixelsPerUnit * 0.68;
            const FontSize fontSize = std::max(1, static_cast<FontSize>(std::min({30.0, widthLimit, heightLimit})));
            std::array<ColorValue, 3> color = frame.children[i].empty()
                ? std::array{0.85, 0.91, 0.93} : std::array{0.66, 0.81, 0.93};
            if (changed[i])
                color = {1.0, 0.69, 0.34};
            else if (match == cell)
                color = {0.45, 0.81, 0.54};
            else if (selection == cell || (!visited.empty() && visited.back() == i))
                color = {1.0, 0.82, 0.46};
            else if (seen[i])
                color = {0.57, 0.70, 0.90};
            auto* actor = drawKey(renderer, left + (j + 0.5) * treeCellWidth, page.y,
                                  key, color, fontSize);
            cells.emplace(actor, cell);
        }
    }
}

void TreeView::showPanel(const std::string& title, const std::string& input,
                        const std::string& selected, const std::string& message) {
    heading->SetInput(title.c_str());
    entry->SetInput(input.c_str());
    selectionLabel->SetInput(selected.c_str());
    notice->SetInput(message.c_str());
}

std::optional<std::pair<PageIndex, EntryIndex>> TreeView::pick(Pixel x, Pixel y) {
    vtkNew<vtkPropPicker> picker;
    if (picker->Pick(x, y, 0, &renderer)) {
        const auto cell = cells.find(picker->GetActor());
        if (cell != cells.end())
            return cell->second;
    }
    return std::nullopt;
}
