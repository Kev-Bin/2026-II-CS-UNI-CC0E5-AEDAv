/** @file rectangle_tree_main.cpp
 * @brief Aplicación RectangleTreeVTK para editar y consultar un R-tree o reproducir la demo.
 */
#include "RectangleTreeView.h"
#include "../demos/RectangleTreeExamples.h"
#include <vtkActorCollection.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkCommand.h>
#include <vtkInteractorStyleImage.h>
#include <vtkNew.h>
#include <vtkObjectFactory.h>
#include <vtkPropCollection.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkTextProperty.h>
#include <iostream>
#include <sstream>
#include <string_view>

namespace {

RectangleTreeFrame queryFrame(const RectangleTree& tree, const Rectangle& region,
                              const std::string& title) {
    RectangleTreeFrame frame{tree.snapshot(), title, region, {}, {}};
    std::vector<RectangleTree::Node> results;
    std::vector<RectangleTree::SearchPath> visited;
    tree.search(region, results, &visited);
    for (const auto& node : results)
        frame.matches.push_back({node.getValue(), node.getRef()});
    for (const auto& path : visited) {
        PageIndex page = *frame.tree.root;
        for (const EntryIndex child : path)
            page = frame.tree.pages[page].children[child];
        frame.visited.push_back(page);
    }
    return frame;
}

std::vector<RectangleTreeFrame> makeFrames() {
    using namespace rectangle_tree_examples;
    RectangleTree tree;
    std::vector<RectangleTreeFrame> frames;
    auto capture = [&](const std::string& title) {
        frames.push_back({tree.snapshot(), title, {}, {}, {}});
    };
    capture("Inicio");
    for (const auto& record : records) {
        insert(tree, record);
        std::string title = "Insertar Ref " + std::to_string(record.ref);
        if (record.ref == 5)
            title += " / division de raiz";
        capture(title);
    }
    frames.push_back(queryFrame(tree, query, "Consulta en dos ramas"));
    frames.push_back(queryFrame(tree, {2, 2, 2, 2}, "Consulta por un punto"));
    remove(tree, records[3]);
    frames.push_back(queryFrame(tree, query, "Borrar Ref 4 / contraccion de raiz"));
    for (const auto& record : records)
        remove(tree, record);
    capture("Vaciado");
    return frames;
}

class RectangleTreeSession {
public:
    RectangleTreeSession(RectangleTreeView& view, vtkRenderWindow& window,
                         vtkRenderWindowInteractor& input)
        : m_view(view), m_window(window), m_input(input), m_frames(makeFrames()) {}

    void draw() const {
        if (m_demo) {
            m_view.draw(m_frames[m_step], "Demo  " + std::to_string(m_step + 1) + "/" +
                                          std::to_string(m_frames.size()),
                        "Flechas: pasos   R: reiniciar   Tab: editar", "");
        } else if (m_operation == Operation::None) {
            m_view.draw(m_frame, treeStatus(),
                        "I: insertar   B: borrar   C: consultar   Tab: demo", "");
        } else {
            m_view.draw(m_frame, treeStatus(), "Enter: aplicar   Esc: cancelar   Tab: demo",
                        prompt() + m_entry + "_");
        }
        m_window.Render();
    }

    void key() {
        const InputChar* symbol = m_input.GetKeySym();
        if (!symbol)
            return;
        const std::string_view key = symbol;
        if (key == "Tab") {
            m_demo = !m_demo;
        } else if (m_demo) {
            if (!demoKey(key))
                return;
        } else if (!editKey(key)) {
            return;
        }
        draw();
    }

private:
    enum class Operation { None, Insert, Remove, Query };

    std::string treeStatus() const {
        return "Arbol editable  |  Registros: " + std::to_string(m_tree.size());
    }

    std::string prompt() const {
        switch (m_operation) {
        case Operation::Insert: return "Insertar (xMin yMin xMax yMax Ref): ";
        case Operation::Remove: return "Borrar (xMin yMin xMax yMax Ref): ";
        case Operation::Query: return "Consulta (xMin yMin xMax yMax): ";
        case Operation::None: return {};
        }
        return {};
    }

    bool demoKey(std::string_view key) {
        if (key == "Right" && m_step + 1 < m_frames.size())
            ++m_step;
        else if (key == "Left" && m_step > 0)
            --m_step;
        else if (key == "r" || key == "R")
            m_step = 0;
        else
            return false;
        return true;
    }

    bool editKey(std::string_view key) {
        if (m_operation == Operation::None) {
            if (key == "i" || key == "I")
                m_operation = Operation::Insert;
            else if (key == "b" || key == "B")
                m_operation = Operation::Remove;
            else if (key == "c" || key == "C")
                m_operation = Operation::Query;
            else
                return false;
            m_frame.title = "Separa los valores con espacios";
        } else if (key == "Escape") {
            finishEdit();
            m_frame.title = "Operacion cancelada";
        } else if (key == "Return" || key == "KP_Enter") {
            applyEdit();
        } else if (key == "BackSpace") {
            if (!m_entry.empty())
                m_entry.pop_back();
        } else {
            const InputChar value = m_input.GetKeyCode();
            constexpr std::string_view allowed = "0123456789.+-eE ";
            if (m_entry.size() >= 160 || !allowed.contains(value))
                return false;
            m_entry += value;
        }
        return true;
    }

    void finishEdit() {
        m_operation = Operation::None;
        m_entry.clear();
    }

    void applyEdit() {
        std::istringstream fields(m_entry);
        Rectangle rect;
        Ref ref = 0;
        const bool query = m_operation == Operation::Query;
        if (!(fields >> rect.xMin >> rect.yMin >> rect.xMax >> rect.yMax) ||
            (!query && !(fields >> ref)) || !(fields >> std::ws).eof()) {
            m_frame.title = "Entrada invalida. Revisa los valores e intenta otra vez";
            return;
        }
        if (!rect.valid()) {
            m_frame.title = "Los minimos deben ser menores o iguales a los maximos";
            return;
        }
        if (query) {
            m_frame = queryFrame(m_tree, rect, "Resultado de la consulta");
        } else if (m_operation == Operation::Insert) {
            const bool inserted = m_tree.push(rect, ref);
            m_frame = {m_tree.snapshot(), inserted ? "Registro insertado" : "El registro ya existe",
                       {}, {}, {}};
        } else {
            const bool removed = m_tree.remove(rect, ref);
            m_frame = {m_tree.snapshot(), removed ? "Registro borrado" : "El registro no existe",
                       {}, {}, {}};
        }
        finishEdit();
    }

public:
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

        m_demo = true;
        for (StepIndex i = 0; i < m_frames.size(); ++i) {
            m_step = i;
            draw();
            const bool empty = !m_frames[i].tree.root;
            if ((spatial.GetActors()->GetNumberOfItems() == 0) != empty ||
                (hierarchy.GetActors()->GetNumberOfItems() == 0) != empty)
                return false;
        }
        const auto lastStep = m_step;
        const bool stereo = m_window.GetStereoRender();
        sendKey("3", '3');
        if (m_step != lastStep || m_window.GetStereoRender() != stereo)
            return false;

        sendKey("Tab", '\t');
        sendKey("i", 'i');
        typeEntry("-1.5 0 2 2 30");
        sendKey("BackSpace", '\b');
        sendKey("Return", '\r');
        if (!m_tree.contains({-1.5, 0, 2, 2}, 3) || m_operation != Operation::None)
            return false;
        if (!verifyLabelZoom(spatial) || !verifyLabelZoom(hierarchy))
            return false;

        sendKey("c", 'c');
        typeEntry("2 2 2 2");
        sendKey("Return", '\r');
        if (m_frame.matches.size() != 1 || m_frame.matches.front().ref != 3 ||
            m_frame.visited.size() != 1)
            return false;

        sendKey("i", 'i');
        typeEntry("5 5 1 1 4");
        sendKey("Return", '\r');
        if (m_tree.size() != 1 || m_operation != Operation::Insert)
            return false;
        sendKey("Escape", '\x1b');
        sendKey("Tab", '\t');
        sendKey("Left");
        sendKey("Tab", '\t');
        if (m_demo || m_step != lastStep - 1 || m_tree.size() != 1 || !m_entry.empty())
            return false;

        sendKey("b", 'b');
        typeEntry("-1.5 0 2 2 3");
        sendKey("Return", '\r');
        return m_tree.empty() && !m_frame.tree.root && m_operation == Operation::None;
    }

private:
    bool verifyLabelZoom(vtkRenderer& renderer) {
        auto* props = renderer.GetViewProps();
        vtkCollectionSimpleIterator cursor;
        props->InitTraversal(cursor);
        while (auto* prop = props->GetNextProp(cursor)) {
            auto* label = vtkBillboardTextActor3D::SafeDownCast(prop);
            if (!label)
                continue;

            const Pixel* origin = renderer.GetOrigin();
            const auto* size = renderer.GetSize();
            m_input.SetEventPosition(origin[0] + size[0] / 2, origin[1] + size[1] / 2);
            auto* text = label->GetTextProperty();
            const FontSize initial = text->GetFontSize();
            m_input.InvokeEvent(vtkCommand::MouseWheelForwardEvent);
            const FontSize larger = text->GetFontSize();
            m_input.InvokeEvent(vtkCommand::MouseWheelBackwardEvent);
            return larger > initial && text->GetFontSize() < larger;
        }
        return false;
    }

    void sendKey(const InputChar* symbol, InputChar value = 0) {
        m_input.SetKeyEventInformation(0, 0, value, 0, symbol);
        m_input.InvokeEvent(vtkCommand::KeyPressEvent);
        m_input.InvokeEvent(vtkCommand::CharEvent);
    }

    void typeEntry(std::string_view entry) {
        for (InputChar value : entry) {
            const InputChar symbol[] = {value, '\0'};
            sendKey(symbol, value);
        }
    }

    RectangleTreeView& m_view;
    vtkRenderWindow& m_window;
    vtkRenderWindowInteractor& m_input;
    std::vector<RectangleTreeFrame> m_frames;
    StepIndex m_step = 0;
    RectangleTree m_tree;
    RectangleTreeFrame m_frame{{}, "Elige una operacion para empezar", {}, {}, {}};
    bool m_demo = false;
    Operation m_operation = Operation::None;
    std::string m_entry;
};

class RectangleTreeInputStyle : public vtkInteractorStyleImage {
public:
    static RectangleTreeInputStyle* New();
    vtkTypeMacro(RectangleTreeInputStyle, vtkInteractorStyleImage);

    void OnChar() override {
        // Los caracteres de edición se procesan en KeyPressEvent.
        const InputChar key = Interactor->GetKeyCode();
        if (key == 'q' || key == 'Q')
            Superclass::OnChar();
    }
};

vtkStandardNewMacro(RectangleTreeInputStyle);

} // namespace

ExitCode main(ArgCount argc, InputChar* argv[]) {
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
    RectangleTreeSession session(view, *window, *input);
    input->AddObserver(vtkCommand::KeyPressEvent, &session, &RectangleTreeSession::key);
    input->Initialize();
    if (test) {
        if (session.verify(*spatial, *hierarchy))
            return 0;
        std::cerr << "Fallo la verificacion de la demo RectangleTreeVTK\n";
        return 1;
    }

    session.draw();
    input->Start();
}
