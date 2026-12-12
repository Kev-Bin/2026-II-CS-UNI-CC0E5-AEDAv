#include <vtkActor.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkCamera.h>
#include <vtkCommand.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSphereSource.h>
#include <vtkTextProperty.h>

#include <iostream>
#include <string_view>
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkObjectFactory.h>
#include <vtkPropPicker.h>
#include "GraphView.h"
#include "../containers/containers/Graphs/AStar.h"

struct Timer {
    vtkActor* vertex;
    vtkRenderWindowInteractor* interactor;
    bool test;
    int ticks = 0;

    void update() {
        ++ticks;
        if (ticks % 2)
            vertex->GetProperty()->SetColor(1.0, 0.55, 0.1);
        else
            vertex->GetProperty()->SetColor(0.2, 0.75, 1.0);
        interactor->Render();
        if (test && ticks >= 2)
            interactor->TerminateApp();
    }
};

int smokeTest() {
    const bool test = true;
    vtkNew<vtkSphereSource> sphere;
    sphere->SetThetaResolution(48);
    sphere->SetPhiResolution(48);
    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(sphere->GetOutputPort());
    vtkNew<vtkActor> vertex;
    vertex->SetMapper(mapper);
    vertex->GetProperty()->SetColor(0.2, 0.75, 1.0);

    vtkNew<vtkBillboardTextActor3D> label;
    label->SetInput("A");
    label->SetPosition(0, 0, 0.55);
    label->GetTextProperty()->SetFontSize(32);
    label->GetTextProperty()->SetJustificationToCentered();
    label->GetTextProperty()->SetVerticalJustificationToCentered();

    vtkNew<vtkRenderer> renderer;
    renderer->SetBackground(0.05, 0.09, 0.16);
    renderer->AddActor(vertex);
    renderer->AddActor(label);
    renderer->GetActiveCamera()->ParallelProjectionOn();
    renderer->ResetCamera();
    renderer->GetActiveCamera()->SetParallelScale(2.0);

    vtkNew<vtkRenderWindow> window;
    window->AddRenderer(renderer);
    window->SetSize(800, 600);
    window->SetWindowName("GraphVTK - Prueba de renderizado");
    vtkNew<vtkRenderWindowInteractor> interactor;
    interactor->SetRenderWindow(window);
    Timer timer{vertex, interactor, test};
    interactor->AddObserver(vtkCommand::TimerEvent, &timer, &Timer::update);
    interactor->Initialize();
    window->Render();
    if (!interactor->CreateRepeatingTimer(500)) {
        std::cerr << "No se pudo iniciar el temporizador VTK.\n";
        return 1;
    }
    interactor->Start();
    return test && timer.ticks < 2 ? 1 : 0;
}

class Playback {
    using Event = AStarEvent<double>;
    graph_examples::Grafo graph = graph_examples::CrearMapa();
    GraphSnapshot snapshot{graph, [](const graph_examples::Punto& point) {
        const std::string name = "(" + std::to_string(static_cast<int>(point.x)) + ", " +
            std::to_string(static_cast<int>(point.y)) + ")";
        return GraphSnapshot::Vertex{name, point.x, point.y};
    }};
    GraphView view;
    vtkRenderWindowInteractor& interactor;
    Ref source = graph_examples::IdMapa(2, 7);
    Ref target = graph_examples::IdMapa(20, 7);
    bool choosingTarget = false;
    bool playing = false;
    size_t step = 0;
    int delay = 100;
    int timer = 0;
    std::vector<Event> events;
    std::vector<size_t> frames;
    PathResult<double> result;

    void prepare() {
        playing = false;
        step = 0;
        events.clear();
        frames = {0};
        auto estimate = [](const auto& a, const auto& b) {
            return std::abs(a.x - b.x) + std::abs(a.y - b.y);
        };
        result = aStar(graph, source, target, estimate, [&](const Event& event) {
            if (event.step == AStarStep::Expand && events.size() > 1)
                frames.push_back(events.size());
            events.push_back(event);
        });
        frames.push_back(events.size());
        frames.push_back(events.size());
    }

    void render() {
        for (const auto& [id, actor] : view.vertices)
            actor->GetProperty()->SetColor(0.45, 0.50, 0.58);
        for (const auto& [ends, actor] : view.edges) {
            actor->GetProperty()->SetColor(0.38, 0.48, 0.61);
            actor->GetProperty()->SetLineWidth(1);
        }
        view.vertices.at(source)->GetProperty()->SetColor(0.2, 0.8, 0.95);
        if (!choosingTarget && source != target)
            view.vertices.at(target)->GetProperty()->SetColor(0.95, 0.45, 0.65);
        std::map<Ref, Event> scores;
        std::optional<Ref> current;
        size_t expanded = 0;
        for (size_t i = 0; i < frames[step]; ++i) {
            const auto& event = events[i];
            auto* color = view.vertices.at(event.vertex)->GetProperty();
            if (event.step == AStarStep::Open) {
                scores.insert_or_assign(event.vertex, event);
                color->SetColor(0.24, 0.63, 1.0);
                if (i >= frames[step - 1] && event.parent != event.vertex) {
                    view.edges.at({std::min(event.parent, event.vertex),
                                   std::max(event.parent, event.vertex)})
                        ->GetProperty()->SetColor(0.24, 0.63, 1.0);
                }
            } else {
                color->SetColor(0.65, 0.42, 0.88);
                current = event.vertex;
                ++expanded;
            }
        }

        std::ostringstream route;
        route << "Origen " << snapshot.vertices.at(source).label << "     Destino "
              << (choosingTarget ? "elige un vertice" : snapshot.vertices.at(target).label);
        std::ostringstream detail;
        detail << "Expansiones: " << expanded;
        if (step + 1 == frames.size()) {
            if (!result.found) {
                detail << "     Sin camino";
            } else {
                detail << "     Camino encontrado     Costo: " << result.cost;
                for (size_t i = 0; i < result.path.size(); ++i) {
                    const Ref id = result.path[i].getValue();
                    view.vertices.at(id)->GetProperty()->SetColor(0.25, 0.88, 0.47);
                    if (i > 0) {
                        const Ref previous = result.path[i - 1].getValue();
                        auto* edge = view.edges.at({std::min(previous, id), std::max(previous, id)})
                            ->GetProperty();
                        edge->SetColor(0.25, 0.88, 0.47);
                        edge->SetLineWidth(4);
                    }
                }
            }
        } else if (current) {
            view.vertices.at(*current)->GetProperty()->SetColor(1.0, 0.55, 0.1);
            const auto& score = scores.at(*current);
            detail << "     Actual: " << snapshot.vertices.at(*current).label
                   << "     g=" << score.g << "     h=" << score.h << "     f=" << score.f;
        } else if (!choosingTarget) {
            detail << "     Pulsa Espacio para iniciar";
        }
        view.showStatus(route.str(), detail.str());
        interactor.Render();
    }

public:
    Playback(vtkRenderer& renderer, vtkRenderer& footer, vtkRenderWindowInteractor& input)
        : view(renderer, footer), interactor(input) {
        view.draw(snapshot, true);
        prepare();
    }

    void refreshTimer() {
        if (timer)
            interactor.DestroyTimer(timer);
        timer = interactor.CreateRepeatingTimer(delay);
    }

    void tick() {
        if (!playing)
            return;
        ++step;
        playing = step + 1 < frames.size();
        render();
    }

    void key() {
        const std::string_view key = interactor.GetKeySym();
        if (key == "space" && !choosingTarget) {
            if (step + 1 == frames.size())
                step = 0;
            playing = !playing;
        } else if (key == "Right" && !choosingTarget) {
            playing = false;
            step = std::min(step + 1, frames.size() - 1);
        } else if (key == "Left") {
            playing = false;
            if (step)
                --step;
        } else if (key == "r" || key == "R") {
            prepare();
        } else if (key == "plus" || key == "equal" || key == "minus") {
            constexpr int increment = 25;
            delay = std::clamp(delay + (key == "minus" ? increment : -increment), 25, 2000);
            refreshTimer();
        }
        render();
    }

    void click() {
        vtkNew<vtkPropPicker> picker;
        picker->PickFromListOn();
        for (const auto& [id, actor] : view.vertices)
            picker->AddPickList(actor);
        const int* position = interactor.GetEventPosition();
        picker->Pick(position[0], position[1], 0, interactor.FindPokedRenderer(position[0], position[1]));
        for (const auto& [id, actor] : view.vertices) {
            if (picker->GetActor() != actor)
                continue;
            if (choosingTarget)
                target = id;
            else
                source = id;
            choosingTarget = !choosingTarget;
            prepare();
            render();
            break;
        }
    }

    void start() { render(); }

    bool verify() {
        if (snapshot.vertices.size() != 333 || snapshot.edges.size() != 612 ||
            !result.found || result.cost != 22 || result.path.size() != 23 ||
            result.expanded >= snapshot.vertices.size())
            return false;
        step = 1;
        render();
        step = frames.size() - 1;
        render();
        return true;
    }
};

class GraphCameraStyle : public vtkInteractorStyleTrackballCamera {
    std::array<int, 2> pressPosition{};
    bool pressed = false;
    bool dragged = false;
    bool selecting = false;

public:
    static GraphCameraStyle* New();
    vtkTypeMacro(GraphCameraStyle, vtkInteractorStyleTrackballCamera);

    std::function<void()> selectVertex;

    // La cámara solo responde al movimiento del ratón. TimerEvent también
    // se usa para reproducir A* y el estilo base puede aplicarlo a la cámara.
    void OnTimer() override {}

    void OnLeftButtonDown() override {
        const int* position = Interactor->GetEventPosition();
        pressPosition = {position[0], position[1]};
        pressed = true;
        dragged = false;
        selecting = !Interactor->GetShiftKey() && !Interactor->GetControlKey();
        Superclass::OnLeftButtonDown();
    }

    void OnMouseMove() override {
        if (pressed && !dragged) {
            const int* position = Interactor->GetEventPosition();
            const int dx = position[0] - pressPosition[0];
            const int dy = position[1] - pressPosition[1];
            dragged = dx * dx + dy * dy >= 16;
            if (!dragged)
                return;
        }
        Superclass::OnMouseMove();
    }

    void OnLeftButtonUp() override {
        const bool click = pressed && !dragged && selecting;
        pressed = false;
        Superclass::OnLeftButtonUp();
        if (click && selectVertex)
            selectVertex();
    }
};

vtkStandardNewMacro(GraphCameraStyle);

bool verifyCamera(GraphCameraStyle& style, vtkRenderWindowInteractor& input, vtkCamera& camera) {
    int selections = 0;
    style.selectVertex = [&] { ++selections; };
    std::array<double, 3> before;
    std::array<double, 3> after;
    camera.GetPosition(before.data());

    input.SetEventPosition(400, 400);
    style.OnLeftButtonDown();
    style.OnTimer();
    input.SetEventPosition(401, 400);
    style.OnMouseMove();
    style.OnLeftButtonUp();
    camera.GetPosition(after.data());
    const bool clickSelectedWithoutRotation = selections == 1 && before == after;

    style.OnLeftButtonDown();
    input.SetEventPosition(441, 420);
    style.OnMouseMove();
    style.OnLeftButtonUp();
    camera.GetPosition(after.data());
    style.selectVertex = {};
    if (!clickSelectedWithoutRotation || selections != 1 || before == after) {
        std::cerr << "Camera test failed: click=" << clickSelectedWithoutRotation
                  << ", selections=" << selections << ", rotated=" << (before != after) << '\n';
        return false;
    }
    return true;
}

int main(int argc, char** argv) {
    const bool test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";

    vtkNew<vtkRenderer> renderer;
    renderer->SetBackground(0.98, 0.95, 0.88);
    renderer->SetViewport(0, 0.20, 1, 1);
    vtkNew<vtkRenderer> footer;
    footer->SetViewport(0, 0, 1, 0.20);
    footer->InteractiveOff();
    vtkNew<vtkRenderWindow> window;
    window->AddRenderer(renderer);
    window->AddRenderer(footer);
    window->SetSize(1060, 760);
    window->SetWindowName("GraphVTK - Busqueda A*");
    vtkNew<vtkRenderWindowInteractor> interactor;
    interactor->SetRenderWindow(window);
    Playback playback(*renderer, *footer, *interactor);
    vtkNew<GraphCameraStyle> style;
    style->selectVertex = [&] { playback.click(); };
    interactor->SetInteractorStyle(style);
    interactor->AddObserver(vtkCommand::TimerEvent, &playback, &Playback::tick);
    interactor->AddObserver(vtkCommand::KeyPressEvent, &playback, &Playback::key);
    interactor->Initialize();
    if (test) {
        playback.start();
        return playback.verify() && verifyCamera(*style, *interactor, *renderer->GetActiveCamera())
            ? smokeTest() : 1;
    }
    playback.refreshTimer();
    playback.start();
    interactor->Start();
}
