#pragma once

#include <optional>
#include <string>
#include <vector>
#include "../containers/containers/Trees/RectangleTree/RectangleTreeSnapshot.h"

class vtkRenderer;

struct RectangleTreeFrame {
    RectangleTreeSnapshot tree;
    std::string title;
    std::optional<Rectangle> region;
    std::vector<RectangleTreeSnapshot::Entry> matches;
    std::vector<size_t> visited;
};

class RectangleTreeView {
public:
    RectangleTreeView(vtkRenderer& spatial, vtkRenderer& hierarchy);
    void draw(const RectangleTreeFrame& frame, const std::string& progress);

private:
    vtkRenderer& m_spatial;
    vtkRenderer& m_hierarchy;
};
