/** @file tree_main.cpp
 * @brief Aplicación TreeVTK para buscar y editar claves y reproducir el rebalanceo.
 */
#include "../containers/containers/Trees/BTree/BTree.h"
#include "../containers/containers/Trees/BTree/BPlusTree/BPlusTree.h"
#include "../containers/containers/Trees/BTree/BStarTree/BStarTree.h"
#include "TreeView.h"
#include "TreeSearch.h"
#include <vtkCommand.h>
#include <vtkInteractorStyleImage.h>
#include <vtkNew.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkObjectFactory.h>
#include <algorithm>
#include <charconv>
#include <iostream>
#include <string_view>
#include <variant>

namespace {

using Tree = BTree<BTreeAscTraits<int>>;
using PlusTree = BPlusTree<BPlusTreeAscTraits<int>>;
using StarTree = BStarTree<BStarTreeAscTraits<int>>;
using Trees = std::variant<Tree, PlusTree, StarTree>;
using Snapshot = BTreeSnapshot<int, Ref>;
using RebalanceTrace = BTreeRebalanceTrace<int, Ref>;

enum class TreeType { Classic, Plus, Star };

Trees makeTree(TreeType type) {
    switch (type) {
        case TreeType::Plus: return Trees(std::in_place_type<PlusTree>, 3);
        case TreeType::Star: return Trees(std::in_place_type<StarTree>, 4);
        default: return Trees(std::in_place_type<Tree>, 3);
    }
}

struct Operation {
    bool insert;
    int value;
    Ref ref;

    void apply(Trees& trees) const {
        std::visit([&](auto& tree) {
            if (insert)
                tree.push(value, ref);
            else
                tree.remove(value, ref);
        }, trees);
    }

    RebalanceTrace applyTraced(Trees& trees) const {
        return std::visit([&](auto& tree) {
            return insert ? tree.pushTraced(value, ref) : tree.removeTraced(value, ref);
        }, trees);
    }

    std::string label() const {
        return std::string(insert ? "Insertar (" : "Borrar (") +
            std::to_string(value) + ", " + std::to_string(ref) + ")";
    }
};

constexpr Operation demoOperations[] = {
    {true, 10, 1}, {true, 20, 2}, {true, 30, 3}, {false, 10, 1},
    {true, 40, 4}, {true, 50, 5}, {true, 60, 6}, {true, 25, 7}, {false, 40, 4}
};

std::string repairLabel(const RebalanceTrace::Frame& frame) {
    std::string label = frame.before ? "Antes | " : "Despues | ";
    switch (frame.event) {
        case BTreeRebalance::createRoot: return label + "Crear raiz";
        case BTreeRebalance::growRoot: return label + "Dividir y elevar la raiz";
        case BTreeRebalance::shrinkRoot: return label + "Contraer la raiz";
        case BTreeRebalance::emptyRoot: return label + "Retirar la raiz vacia";
        case BTreeRebalance::borrow: label += "Prestar una clave"; break;
        case BTreeRebalance::split: label += "Dividir"; break;
        case BTreeRebalance::merge: label += "Fusionar"; break;
        case BTreeRebalance::redistribute: label += "Redistribuir"; break;
    }
    return label + " (" + std::to_string(frame.from) + " -> " + std::to_string(frame.to) + " paginas)";
}

TreeFrame makeFrame(const std::string& operation, const Snapshot& snapshot, bool repair = false) {
    TreeFrame frame{operation, layoutTree(snapshot), {}, {}, {}};
    for (const auto& page : snapshot.pages) {
        auto& labels = frame.keys.emplace_back();
        for (const auto& [value, ref] : page.entries)
            labels.push_back(std::to_string(value));
        if (repair && labels.empty())
            labels.emplace_back("vacia");
        frame.children.push_back(page.children);
        frame.nextLeaves.push_back(page.nextLeaf);
    }
    return frame;
}

bool verify(const std::vector<std::pair<std::string, Snapshot>>& demo) {
    using Entries = std::vector<std::pair<int, Ref>>;
    const auto& empty = demo[0].second;
    const auto& single = demo[1].second;
    const auto& split = demo[3].second;
    const auto& merged = demo[4].second;
    if (empty.root || !empty.pages.empty() ||
        single.root != 0 || single.pages.size() != 1 ||
        single.pages[0].entries != Entries{{10, 1}} ||
        split.order != 3 || split.root != 0 || split.pages.size() != 3 ||
        split.pages[0].entries != Entries{{20, 2}} ||
        split.pages[0].children != std::vector<std::size_t>{1, 2} ||
        split.pages[1].entries != Entries{{10, 1}} ||
        split.pages[2].entries != Entries{{30, 3}} ||
        merged.root != 0 || merged.pages.size() != 1 ||
        merged.pages[0].entries != Entries{{20, 2}, {30, 3}})
        return false;

    Tree duplicates;
    duplicates.push(7, 1);
    duplicates.push(7, 2);
    const auto snapshot = duplicates.snapshot();
    if (!snapshot.root)
        return false;
    auto entries = snapshot.pages[*snapshot.root].entries;
    std::sort(entries.begin(), entries.end());
    return entries == Entries{{7, 1}, {7, 2}};
}

class TreePlayback {
    TreeView& view;
    vtkRenderWindowInteractor& input;
    TreeType type;
    Trees tree;
    std::vector<Operation> operations;
    std::vector<std::pair<std::string, Snapshot>> history;
    std::vector<RebalanceTrace> repairs;
    std::size_t step = 0;
    Ref nextRef = 1;
    std::optional<std::pair<std::size_t, std::size_t>> selection;
    std::string typed;
    std::string typedRef;
    bool editingRef = false;
    std::string message;

    struct Search {
        int value;
        std::optional<Ref> reference;
        TreeSearchTrace trace;
        std::size_t visible;
        bool playing;

        bool finished() const { return visible == trace.pages.size(); }
    };
    std::optional<Search> search;

    struct RepairPlayback {
        std::size_t frame = 0;
        bool playing = true;
    };
    std::optional<RepairPlayback> repair;

    const RebalanceTrace::Frame& currentRepair() const {
        return repairs[step - 1].frames[repair->frame];
    }

    bool verifyRepairs() const {
        bool growth = false;
        bool split = false;
        bool merge = false;
        bool redistribution = false;
        bool borrow = false;
        if (repairs.size() != operations.size())
            return false;
        for (const auto& trace : repairs) {
            if (!trace.complete || trace.frames.size() % 2 != 0)
                return false;
            for (size_t i = 0; i < trace.frames.size(); i += 2) {
                const auto& before = trace.frames[i];
                const auto& after = trace.frames[i + 1];
                if (!before.before || after.before || before.event != after.event ||
                    before.from != after.from || before.to != after.to)
                    return false;
                growth |= after.event == BTreeRebalance::growRoot;
                split |= after.event == BTreeRebalance::split;
                merge |= after.event == BTreeRebalance::merge;
                redistribution |= after.event == BTreeRebalance::redistribute;
                borrow |= after.event == BTreeRebalance::borrow;
            }

            for (const auto& frame : trace.frames) {
                const auto& snapshot = frame.snapshot;
                if (!snapshot.root) {
                    if (!snapshot.pages.empty() || !frame.affected.empty())
                        return false;
                    continue;
                }
                if (frame.affected.empty() || *snapshot.root >= snapshot.pages.size())
                    return false;
                for (const auto page : frame.affected)
                    if (page >= snapshot.pages.size())
                        return false;
                for (const auto& page : snapshot.pages) {
                    if (!page.children.empty() && page.children.size() != page.entries.size() + 1)
                        return false;
                    for (const auto child : page.children)
                        if (child >= snapshot.pages.size())
                            return false;
                    if (page.nextLeaf && (*page.nextLeaf >= snapshot.pages.size() ||
                                          !snapshot.pages[*page.nextLeaf].children.empty()))
                        return false;
                }
            }
        }
        return growth && merge && split && (type != TreeType::Classic || borrow) &&
            (type != TreeType::Star || redistribution);
    }

    Snapshot takeSnapshot() const {
        return std::visit([](const auto& value) { return value.snapshot(); }, tree);
    }

    void append(Operation operation) {
        if (step < operations.size()) {
            std::visit([](auto& value) { value.clear(); }, tree);
            operations.resize(step);
            repairs.resize(step);
            history.resize(step + 1);
            for (const auto& previous : operations)
                previous.apply(tree);
        }
        repairs.push_back(operation.applyTraced(tree));
        operations.push_back(operation);
        history.emplace_back(operation.label(), takeSnapshot());
        ++step;
        selection.reset();
        search.reset();
        repair.reset();
    }

    std::optional<int> readKey() {
        int value{};
        const auto [end, error] = std::from_chars(typed.data(), typed.data() + typed.size(), value);
        if (error != std::errc{} || end != typed.data() + typed.size()) {
            message = "Escribe un entero valido.";
            return std::nullopt;
        }
        return value;
    }

    void insert() {
        const auto value = readKey();
        if (!value)
            return;
        append({true, *value, nextRef++});
        typed.clear();
    }

    void startSearch() {
        const auto value = readKey();
        if (!value)
            return;
        std::optional<Ref> reference;
        if (!typedRef.empty()) {
            Ref ref{};
            const auto [end, error] = std::from_chars(typedRef.data(), typedRef.data() + typedRef.size(), ref);
            if (error != std::errc{} || end != typedRef.data() + typedRef.size()) {
                message = "Escribe una referencia entera o deja Ref vacia.";
                return;
            }
            reference = ref;
        }
        const auto compare = std::visit([](const auto& model) { return model.getComp(); }, tree);
        auto trace = traceTreeSearch(history[step].second, *value, compare, type == TreeType::Plus, reference);
        const auto pageCount = trace.pages.size();
        search = Search{*value, reference, std::move(trace), std::min(pageCount, std::size_t{1}), pageCount > 1};
        selection.reset();
    }

    void remove() {
        if (!selection) {
            message = "Selecciona una clave con el raton.";
            return;
        }
        const auto [page, cell] = *selection;
        const auto& selectedPage = history[step].second.pages[page];
        if (type == TreeType::Plus && !selectedPage.children.empty()) {
            message = "Para borrar un registro, selecciona su celda en una hoja.";
            return;
        }
        const auto [value, ref] = selectedPage.entries[cell];
        append({false, value, ref});
    }

    void updatePanel() {
        const auto& snapshot = history[step].second;
        const std::array<const char*, 3> names{"B", "B+", "B*"};
        const std::string title = std::string(names[static_cast<std::size_t>(type)]) +
            "  (orden " + std::to_string(snapshot.order) + ")   |   Paso " +
            std::to_string(step) + " de " +
            std::to_string(operations.size()) + "   |   " + history[step].first;
        const std::string entry = std::string(editingRef ? "Clave " : "> Clave ") +
            (typed.empty() ? "_" : typed) + (editingRef ? "     > Ref " : "     Ref ") +
            (typedRef.empty() ? "_" : typedRef);
        std::string selected = type == TreeType::Plus ? "Flechas verdes: enlace entre hojas"
                                                     : "Sin selecci\xC3\xB3n";
        if (selection) {
            const auto [page, cell] = *selection;
            const auto [value, ref] = history[step].second.pages[page].entries[cell];
            if (type == TreeType::Plus && !snapshot.pages[page].children.empty())
                selected = "Separador interno   " + std::to_string(value);
            else
                selected = "Clave seleccionada   " + std::to_string(value) +
                    "   (ref. " + std::to_string(ref) + ")";
        }
        std::string notice = message;
        if (search) {
            selected = "Paginas " + std::to_string(search->visible) + "/" +
                std::to_string(search->trace.pages.size());
            if (search->finished()) {
                if (search->trace.match) {
                    const auto [page, cell] = *search->trace.match;
                    selected += "   |   Ref encontrada: " + std::to_string(snapshot.pages[page].entries[cell].second);
                } else {
                    selected += "   |   No existe";
                }
            }
            if (notice.empty()) {
                notice = "Buscar " + std::to_string(search->value);
                if (search->reference)
                    notice += " con ref. " + std::to_string(*search->reference);
                notice += "   |   Espacio Pausar/repetir   Flechas Recorrer   Esc Salir";
            }
        } else if (notice.empty()) {
            if (step > 0 && !repairs[step - 1].frames.empty())
                notice = "T: ver el rebalanceo de este paso.";
            else if (step < operations.size())
                notice = "Editar desde este paso reemplaza los pasos posteriores.";
        }
        view.showPanel(title, entry, selected, notice);
    }

public:
    TreePlayback(TreeView& view, vtkRenderWindowInteractor& input, TreeType type)
        : view(view), input(input), type(type), tree(makeTree(type)) {
        history.emplace_back("Arbol vacio", takeSnapshot());
        if (type == TreeType::Classic) {
            for (const auto& operation : demoOperations) {
                append(operation);
                if (operation.insert)
                    nextRef = operation.ref + 1;
            }
        } else {
            const int last = type == TreeType::Plus ? 8 : 12;
            for (int value = 1; value <= last; ++value)
                append({true, value, nextRef++});
            if (type == TreeType::Plus) {
                for (int value : {5, 8, 1, 2, 6})
                    append({false, value, value});
            } else {
                for (int value : {12, 11, 1, 6, 2, 9})
                    append({false, value, value});
            }
        }
        step = 0;
    }

    void refit() {
        const auto& [operation, snapshot] = history[step];
        if (repair) {
            const auto& frame = currentRepair();
            view.fit(makeFrame(operation, frame.snapshot, true));
        } else {
            view.fit(makeFrame(operation, snapshot));
        }
    }

    void draw() {
        const auto& [operation, snapshot] = history[step];
        if (repair) {
            const auto& frame = currentRepair();
            view.draw(makeFrame(operation, frame.snapshot, true), {}, {}, {}, frame.affected);
            view.showPanel(operation + " | Rebalanceo " + std::to_string(repair->frame + 1) +
                               "/" + std::to_string(repairs[step - 1].frames.size()),
                           repairLabel(frame), "Naranja: paginas afectadas",
                           "Espacio Pausar/repetir   Flechas Recorrer   Esc o T Salir");
            input.Render();
            return;
        }
        std::span<const std::size_t> visited;
        std::optional<std::pair<std::size_t, std::size_t>> match;
        if (search) {
            visited = std::span<const std::size_t>{search->trace.pages}.first(search->visible);
            if (search->finished())
                match = search->trace.match;
        }
        view.draw(makeFrame(operation, snapshot), selection, visited, match);
        updatePanel();
        input.Render();
    }

    void click() {
        if (repair)
            return;
        const int* position = input.GetEventPosition();
        selection = view.pick(position[0], position[1]);
        message.clear();
        draw();
    }

    void tick() {
        if (repair) {
            if (repair->playing) {
                ++repair->frame;
                repair->playing = repair->frame + 1 < repairs[step - 1].frames.size();
                refit();
                draw();
            }
            return;
        }
        if (!search || !search->playing)
            return;
        ++search->visible;
        search->playing = !search->finished();
        draw();
    }

    void key() {
        const std::string_view key = input.GetKeySym();
        if (repair) {
            const auto last = repairs[step - 1].frames.size() - 1;
            if (key == "Escape" || key == "t" || key == "T") {
                repair.reset();
            } else if (key == "Left" || key == "Right") {
                repair->playing = false;
                if (key == "Left" && repair->frame > 0)
                    --repair->frame;
                else if (key == "Right" && repair->frame < last)
                    ++repair->frame;
            } else if (key == "space") {
                if (repair->frame == last)
                    repair->frame = 0;
                repair->playing = !repair->playing;
            } else {
                return;
            }
            refit();
            draw();
            return;
        }
        const auto previousStep = step;
        auto& field = editingRef ? typedRef : typed;
        message.clear();
        if (key == "t" || key == "T") {
            if (step == 0 || repairs[step - 1].frames.empty()) {
                message = step > 0 && !repairs[step - 1].complete
                    ? "No se pudo capturar el rebalanceo." : "Este paso no tiene rebalanceo.";
            } else {
                search.reset();
                selection.reset();
                repair.emplace();
                refit();
            }
        } else if (key == "Tab")
            editingRef = !editingRef;
        else if (key == "b" || key == "B")
            startSearch();
        else if (search && key == "space") {
            if (!search->trace.pages.empty()) {
                if (search->finished())
                    search->visible = 1;
                search->playing = !search->finished() && !search->playing;
            }
        } else if (search && (key == "Left" || key == "Right")) {
            search->playing = false;
            if (key == "Left" && search->visible > 1)
                --search->visible;
            else if (key == "Right" && !search->finished())
                ++search->visible;
        } else if (key == "Return" || key == "KP_Enter")
            insert();
        else if (key == "Delete" || key == "KP_Delete")
            remove();
        else if (key == "BackSpace" && !field.empty())
            field.pop_back();
        else if (key == "Escape") {
            typed.clear();
            typedRef.clear();
            editingRef = false;
            selection.reset();
            search.reset();
        } else if (key == "Right" && step < operations.size()) {
            ++step;
            selection.reset();
        } else if (key == "Left" && step > 0) {
            --step;
            selection.reset();
        } else if (key == "r" || key == "R") {
            step = 0;
            selection.reset();
            search.reset();
        } else if (key == "minus" || key == "KP_Subtract") {
            if (field.empty())
                field.push_back('-');
        } else {
            const char digit = input.GetKeyCode();
            if (digit < '0' || digit > '9' || field.size() >= (editingRef ? 20u : 11u))
                return;
            field.push_back(digit);
        }
        if (step != previousStep)
            refit();
        draw();
    }

    bool verifyEditing() {
        if (!verify(history) || !verifyRepairs())
            return false;
        for (step = 0; step < history.size(); ++step) {
            refit();
            draw();
        }

        step = 3;
        refit();
        input.SetKeyEventInformation(0, 0, 't', 0, "t");
        key();
        if (!repair || !currentRepair().before ||
            currentRepair().event != BTreeRebalance::growRoot ||
            currentRepair().snapshot.pages[0].entries.size() != 3)
            return false;
        tick();
        if (!repair || currentRepair().before || repair->playing ||
            currentRepair().snapshot.pages.size() != 3)
            return false;
        input.SetKeyEventInformation(0, 0, 0, 0, "Left");
        key();
        if (!currentRepair().before || step != 3)
            return false;
        input.SetKeyEventInformation(0, 0, 0, 0, "Escape");
        key();
        if (repair)
            return false;

        const auto& borrow = repairs.back();
        if (borrow.frames.size() != 2 || borrow.frames.back().event != BTreeRebalance::borrow ||
            borrow.frames.back().affected.size() != 3)
            return false;

        typed = "30";
        input.SetKeyEventInformation(0, 0, 'b', 0, "b");
        key();
        if (!search || search->finished() || search->visible != 1)
            return false;
        tick();
        if (!search->finished() || !search->trace.match || step != 3)
            return false;
        input.SetKeyEventInformation(0, 0, 0, 0, "Left");
        key();
        if (search->finished() || step != 3)
            return false;
        input.SetKeyEventInformation(0, 0, 0, 0, "Escape");
        key();
        if (search)
            return false;

        step = 1;
        const Ref insertedRef = nextRef;
        input.SetKeyEventInformation(0, 0, '1', 0, "1");
        key();
        input.SetKeyEventInformation(0, 0, '0', 0, "0");
        key();
        input.SetKeyEventInformation(0, 0, '\r', 0, "Return");
        key();
        auto entries = history[step].second.pages[0].entries;
        std::sort(entries.begin(), entries.end());
        if (history.size() != 3 || entries != std::vector<std::pair<int, Ref>>{{10, 1}, {10, insertedRef}})
            return false;

        input.SetKeyEventInformation(0, 0, '1', 0, "1");
        key();
        input.SetKeyEventInformation(0, 0, '0', 0, "0");
        key();
        input.SetKeyEventInformation(0, 0, '\t', 0, "Tab");
        key();
        typedRef = std::to_string(insertedRef);
        key();
        input.SetKeyEventInformation(0, 0, 'b', 0, "b");
        key();
        if (!search || search->reference != insertedRef || !search->trace.match)
            return false;
        const auto [foundPage, foundCell] = *search->trace.match;
        if (history[step].second.pages[foundPage].entries[foundCell].second != insertedRef)
            return false;
        input.SetKeyEventInformation(0, 0, 0, 0, "Escape");
        key();

        const auto positions = layoutTree(history[step].second);
        const auto& root = positions[0];
        auto* renderer = input.FindPokedRenderer(input.GetSize()[0] / 2, input.GetSize()[1] / 2);
        renderer->SetWorldPoint(root.x - root.width / 2 + treeCellWidth / 2, root.y, 0, 1);
        renderer->WorldToDisplay();
        const double* point = renderer->GetDisplayPoint();
        input.SetEventPosition(static_cast<int>(point[0]), static_cast<int>(point[1]));
        click();
        if (selection != std::pair{std::size_t{0}, std::size_t{0}})
            return false;

        const auto removed = history[step].second.pages[0].entries[0];
        input.SetKeyEventInformation(0, 0, 0, 0, "Delete");
        key();
        const auto& remaining = history[step].second.pages[0].entries;
        return remaining.size() == 1 && remaining[0] != removed;
    }

    bool verifyVariant() {
        if (!verifyRepairs())
            return false;
        using Entry = std::pair<int, Ref>;
        std::vector<Entry> expected;
        bool multipleLeaves = false;
        for (step = 1; step < history.size(); ++step) {
            const auto& operation = operations[step - 1];
            const Entry entry{operation.value, operation.ref};
            if (operation.insert)
                expected.push_back(entry);
            else
                std::erase(expected, entry);

            const auto& snapshot = history[step].second;
            std::vector<Entry> actual;
            std::vector<std::size_t> leaves;
            for (std::size_t i = 0; i < snapshot.pages.size(); ++i) {
                const auto& page = snapshot.pages[i];
                if (page.children.empty())
                    leaves.push_back(i);
                if (type != TreeType::Plus || page.children.empty())
                    actual.insert(actual.end(), page.entries.begin(), page.entries.end());
            }
            std::sort(actual.begin(), actual.end());
            if (actual != expected)
                return false;
            for (int key = 0; key <= 13; ++key) {
                const auto trace = traceTreeSearch(snapshot, key, std::less<int>{},
                                                   type == TreeType::Plus);
                const bool present = std::ranges::any_of(expected, [key](const Entry& entry) {
                    return entry.first == key;
                });
                if (trace.match.has_value() != present)
                    return false;
                if (trace.match) {
                    const auto [page, cell] = *trace.match;
                    const auto& match = snapshot.pages[page];
                    if (match.entries[cell].first != key ||
                        (type == TreeType::Plus && !match.children.empty()))
                        return false;
                }
            }
            multipleLeaves |= leaves.size() > 1;
            if (type == TreeType::Plus) {
                for (std::size_t i = 0; i < leaves.size(); ++i) {
                    const auto next = i + 1 < leaves.size()
                        ? std::optional{leaves[i + 1]} : std::nullopt;
                    if (snapshot.pages[leaves[i]].nextLeaf != next)
                        return false;
                }
            }
            const auto& frames = repairs[step - 1].frames;
            for (std::size_t i = 0; i < frames.size(); ++i) {
                repair = RepairPlayback{i, false};
                refit();
                draw();
            }
            repair.reset();
            refit();
            draw();
        }
        if (!multipleLeaves)
            return false;

        // Editar desde el último fotograma con una segunda copia del valor 7.
        --step;
        const Ref insertedRef = nextRef;
        typed = "7";
        insert();
        const auto& snapshot = history[step].second;
        for (std::size_t i = 0; i < snapshot.pages.size(); ++i) {
            const auto& page = snapshot.pages[i];
            if (type == TreeType::Plus && !page.children.empty())
                continue;
            const auto cell = std::find(page.entries.begin(), page.entries.end(), Entry{7, insertedRef});
            if (cell != page.entries.end()) {
                selection = std::pair{i, static_cast<std::size_t>(cell - page.entries.begin())};
                break;
            }
        }
        if (!selection)
            return false;
        remove();
        std::vector<Entry> remaining;
        for (const auto& page : history[step].second.pages) {
            if (type != TreeType::Plus || page.children.empty())
                remaining.insert(remaining.end(), page.entries.begin(), page.entries.end());
        }
        std::sort(remaining.begin(), remaining.end());
        refit();
        draw();
        if (remaining != expected)
            return false;

        auto duplicates = makeTree(type);
        for (Ref ref = 1; ref <= 12; ++ref)
            Operation{true, 7, ref}.apply(duplicates);
        const auto duplicateSnapshot = std::visit([](const auto& model) {
            return model.snapshot();
        }, duplicates);
        if (duplicateSnapshot.pages.size() <= 1)
            return false;
        for (Ref ref = 1; ref <= 13; ++ref) {
            const auto trace = traceTreeSearch(duplicateSnapshot, 7, std::less<int>{},
                                               type == TreeType::Plus, ref);
            if (trace.match.has_value() != (ref <= 12))
                return false;
            if (trace.match) {
                const auto [page, cell] = *trace.match;
                if (duplicateSnapshot.pages[page].entries[cell] != Entry{7, ref})
                    return false;
            }
        }
        return true;
    }
};

class TreeTabs {
    TreeView& view;
    vtkRenderWindowInteractor& input;
    std::array<TreePlayback, 3> sessions;
    std::size_t active = 0;

public:
    TreeTabs(TreeView& view, vtkRenderWindowInteractor& input)
        : view(view), input(input), sessions{{
            {view, input, TreeType::Classic},
            {view, input, TreeType::Plus},
            {view, input, TreeType::Star}
        }} {}

    void show(std::size_t tab) {
        active = tab;
        view.showActiveTab(active);
        sessions[active].refit();
        sessions[active].draw();
    }

    void resize() {
        sessions[active].refit();
        sessions[active].draw();
    }

    void tick() {
        sessions[active].tick();
    }

    void key() {
        const std::string_view key = input.GetKeySym();
        if (key == "F1")
            show(0);
        else if (key == "F2")
            show(1);
        else if (key == "F3")
            show(2);
        else
            sessions[active].key();
    }

    void click() {
        const int* position = input.GetEventPosition();
        const double height = input.GetSize()[1];
        if (position[1] >= height * treeHeaderStart) {
            if (position[0] >= treeTabLeft) {
                const auto tab = static_cast<std::size_t>((position[0] - treeTabLeft) / treeTabWidth);
                if (tab < sessions.size())
                    show(tab);
            }
        } else if (position[1] >= height * 0.25) {
            sessions[active].click();
        }
    }

    bool verify() {
        show(0);
        if (!sessions[0].verifyEditing())
            return false;
        input.SetKeyEventInformation(0, 0, 0, 0, "F2");
        key();
        if (active != 1 || !sessions[1].verifyVariant())
            return false;
        input.SetEventPosition(treeTabLeft + 2 * treeTabWidth + 20, input.GetSize()[1] - 20);
        click();
        return active == 2 && sessions[2].verifyVariant();
    }
};

class TreeInputStyle : public vtkInteractorStyleImage {
public:
    static TreeInputStyle* New();
    vtkTypeMacro(TreeInputStyle, vtkInteractorStyleImage);

    // Las teclas de la demo se procesan en KeyPressEvent.
    void OnChar() override {}
};

vtkStandardNewMacro(TreeInputStyle);

} // namespace

int main(int argc, char** argv) {
    const bool test = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    vtkNew<vtkRenderer> renderer;
    vtkNew<vtkRenderer> header;
    vtkNew<vtkRenderer> footer;
    vtkNew<vtkRenderWindow> window;
    renderer->SetViewport(0, 0.25, 1, treeHeaderStart);
    header->SetViewport(0, treeHeaderStart, 1, 1);
    header->InteractiveOff();
    footer->SetViewport(0, 0, 1, 0.25);
    footer->InteractiveOff();
    window->AddRenderer(renderer);
    window->AddRenderer(header);
    window->AddRenderer(footer);
    window->SetWindowName("TreeVTK - Arboles B, B+ y B*");
    window->SetSize(900, 600);
    if (test)
        window->SetOffScreenRendering(1);

    TreeView view(*renderer, *header, *footer);
    vtkNew<vtkRenderWindowInteractor> input;
    vtkNew<TreeInputStyle> style;
    input->SetRenderWindow(window);
    input->SetInteractorStyle(style);
    TreeTabs tabs(view, *input);
    input->AddObserver(vtkCommand::KeyPressEvent, &tabs, &TreeTabs::key);
    input->AddObserver(vtkCommand::LeftButtonPressEvent, &tabs, &TreeTabs::click, 1.0f);
    input->AddObserver(vtkCommand::ConfigureEvent, &tabs, &TreeTabs::resize);
    input->AddObserver(vtkCommand::TimerEvent, &tabs, &TreeTabs::tick);
    input->Initialize();
    if (test) {
        if (tabs.verify())
            return 0;
        std::cerr << "La prueba de estructura, edicion y rebalanceo del arbol fallo.\n";
        return 1;
    }
    tabs.show(0);
    if (!input->CreateRepeatingTimer(650))
        std::cerr << "No se pudo iniciar la animacion. Usa las flechas para recorrer la busqueda.\n";
    input->Start();
}
