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

inline constexpr double treeHeaderStart = 0.91;
inline constexpr int treeTabLeft = 16;
inline constexpr int treeTabWidth = 112;

struct TreeFrame {
    std::string operation;
    std::vector<TreePagePosition> positions;
    std::vector<std::vector<std::string>> keys;
    std::vector<std::vector<std::size_t>> children;
    std::vector<std::optional<std::size_t>> nextLeaves;
};

class TreeView {
    vtkRenderer& renderer;
    vtkSmartPointer<vtkTextActor> heading;
    vtkSmartPointer<vtkTextActor> entry;
    vtkSmartPointer<vtkTextActor> selectionLabel;
    vtkSmartPointer<vtkTextActor> notice;
    std::array<vtkSmartPointer<vtkTextActor>, 3> tabs;
    std::map<const vtkActor*, std::pair<std::size_t, std::size_t>> cells;

public:
    TreeView(vtkRenderer& renderer, vtkRenderer& header, vtkRenderer& footer);
    void fit(const TreeFrame& frame);
    void draw(const TreeFrame& frame,
              std::optional<std::pair<std::size_t, std::size_t>> selection,
              std::span<const std::size_t> visited,
              std::optional<std::pair<std::size_t, std::size_t>> match,
              std::span<const std::size_t> affected = {});
    void showPanel(const std::string& title, const std::string& input,
                   const std::string& selected, const std::string& message);
    std::optional<std::pair<std::size_t, std::size_t>> pick(int x, int y);
    void showActiveTab(std::size_t active);
};
