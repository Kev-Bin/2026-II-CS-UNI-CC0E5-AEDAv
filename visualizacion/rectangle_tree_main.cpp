/** @file rectangle_tree_main.cpp
 * @brief Aplicación RectangleTreeVTK para reproducir inserciones, consultas y borrados.
 */
#include "RectangleTreeView.h"
#include "../demos/RectangleTreeExamples.h"
#include <vtkActorCollection.h>
#include <vtkCommand.h>
#include <vtkInteractorStyleImage.h>
#include <vtkNew.h>
#include <vtkObjectFactory.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <iostream>
#include <string_view>

namespace {

std::vector<RectangleTreeFrame> makeFrames() {
    using namespace rectangle_tree_examples;
    RectangleTree tree;
    std::vector<RectangleTreeFrame> frames;
    auto capture = [&](const std::string& title) {
        frames.push_back({tree.snapshot(), title, {}, {}, {}});
    };
    auto search = [&](const std::string& title, const Rectangle& region) {
        capture(title);
        auto& frame = frames.back();
        frame.region = region;
        std::vector<RectangleTree::Node> results;
        std::vector<RectangleTree::SearchPath> visited;
        tree.search(region, results, &visited);
        for (const auto& node : results)
            frame.matches.push_back({node.getValue(), node.getRef()});
        for (const auto& path : visited) {
            size_t page = *frame.tree.root;
            for (const size_t child : path)
                page = frame.tree.pages[page].children[child];
            frame.visited.push_back(page);
        }
    };

    capture("Inicio");
    for (const auto& record : records) {
        insert(tree, record);
        std::string title = "Insertar Ref " + std::to_string(record.ref);
        if (record.ref == 5)
            title += " / division de raiz";
        capture(title);
    }
    search("Consulta en dos ramas", query);
    search("Consulta por un punto", {2, 2, 2, 2});
    remove(tree, records[3]);
    search("Borrar Ref 4 / contraccion de raiz", query);
    for (const auto& record : records)
        remove(tree, record);
    capture("Vaciado");
    return frames;
}

class Playback {
public:
    Playback(RectangleTreeView& view, vtkRenderWindow& window, vtkRenderWindowInteractor& input)
        : m_view(view), m_window(window), m_input(input), m_frames(makeFrames()) {}

    void draw() const {
        m_view.draw(m_frames[m_step], std::to_string(m_step + 1) + "/" +
                                     std::to_string(m_frames.size()));
        m_window.Render();
    }

    void key() {
        const std::string_view key = m_input.GetKeySym();
        if (key == "Right" && m_step + 1 < m_frames.size())
            ++m_step;
        else if (key == "Left" && m_step > 0)
            --m_step;
        else if (key == "r" || key == "R")
            m_step = 0;
        else
            return;
        draw();
    }

    bool verify(vtkRenderer& spatial, vtkRenderer& hierarchy) {
        if (m_frames.size() != 10 || m_frames.front().tree.root ||
            m_frames[5].tree.pages.size() != 3 ||
            m_frames[6].visited.size() != 3 || m_frames[7].visited.size() != 2 ||
            m_frames[6].matches.size() != 4 || m_frames[7].matches.size() != 2 ||
            m_frames[8].tree.pages.size() != 1 ||
            m_frames[8].tree.pages.front().entries.size() != 4 || m_frames.back().tree.root)
            return false;
        for (const auto& entry : m_frames[8].tree.pages.front().entries)
            if (entry.ref == 4)
                return false;

        for (size_t i = 0; i < m_frames.size(); ++i) {
            m_step = i;
            draw();
            const bool empty = !m_frames[i].tree.root;
            if ((spatial.GetActors()->GetNumberOfItems() == 0) != empty ||
                (hierarchy.GetActors()->GetNumberOfItems() == 0) != empty)
                return false;
        }
        const auto lastStep = m_step;
        const bool stereo = m_window.GetStereoRender();
        m_input.SetKeyEventInformation(0, 0, '3', 0, "3");
        m_input.InvokeEvent(vtkCommand::KeyPressEvent);
        m_input.InvokeEvent(vtkCommand::CharEvent);
        return m_step == lastStep && m_window.GetStereoRender() == stereo;
    }

private:
    RectangleTreeView& m_view;
    vtkRenderWindow& m_window;
    vtkRenderWindowInteractor& m_input;
    std::vector<RectangleTreeFrame> m_frames;
    size_t m_step = 0;
};

class RectangleTreeInputStyle : public vtkInteractorStyleImage {
public:
    static RectangleTreeInputStyle* New();
    vtkTypeMacro(RectangleTreeInputStyle, vtkInteractorStyleImage);

    void OnChar() override {
        // Evita el atajo de renderizado estéreo de VTK.
        if (Interactor->GetKeyCode() != '3')
            Superclass::OnChar();
    }
};

vtkStandardNewMacro(RectangleTreeInputStyle);

} // namespace

int main(int argc, char* argv[]) {
    const bool test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    vtkNew<vtkRenderer> spatial;
    vtkNew<vtkRenderer> hierarchy;
    spatial->SetViewport(0, 0, 0.56, 1);
    hierarchy->SetViewport(0.56, 0, 1, 1);
    vtkNew<vtkRenderWindow> window;
    window->SetWindowName("Rectangle Tree");
    window->SetSize(1100, 680);
    window->AddRenderer(spatial);
    window->AddRenderer(hierarchy);
    if (test)
        window->SetOffScreenRendering(1);

    vtkNew<vtkRenderWindowInteractor> input;
    input->SetRenderWindow(window);
    vtkNew<RectangleTreeInputStyle> style;
    input->SetInteractorStyle(style);
    RectangleTreeView view(*spatial, *hierarchy);
    Playback playback(view, *window, *input);
    input->AddObserver(vtkCommand::KeyPressEvent, &playback, &Playback::key);
    input->Initialize();
    if (test) {
        if (playback.verify(*spatial, *hierarchy))
            return 0;
        std::cerr << "Fallo la verificacion de la demo RectangleTreeVTK\n";
        return 1;
    }

    playback.draw();
    input->Start();
}
