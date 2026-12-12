#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

struct TreeSearchTrace {
    std::vector<std::size_t> pages;
    std::optional<std::pair<std::size_t, std::size_t>> match;
};

template <typename Snapshot, typename Value, typename Compare>
TreeSearchTrace traceTreeSearch(const Snapshot& tree, const Value& value,
                                Compare compare, bool leafRecordsOnly,
                                std::optional<typename Snapshot::reference_type> reference = std::nullopt) {
    TreeSearchTrace trace;
    if (!tree.root)
        return trace;

    auto visit = [&](auto& self, std::size_t index) -> bool {
        trace.pages.push_back(index);
        const auto& page = tree.pages[index];
        const auto project = [](const auto& entry) -> const auto& { return entry.first; };
        const auto lower = std::ranges::lower_bound(page.entries, value, compare, project);
        const auto upper = std::upper_bound(lower, page.entries.end(), value,
            [&](const auto& key, const auto& entry) { return compare(key, entry.first); });
        const auto slot = static_cast<std::size_t>(lower - page.entries.begin());
        if (!leafRecordsOnly || page.children.empty()) {
            for (auto entry = lower; entry != upper; ++entry) {
                if (!reference || entry->second == *reference) {
                    trace.match = {index, static_cast<std::size_t>(entry - page.entries.begin())};
                    return true;
                }
            }
        }
        if (page.children.empty())
            return false;

        // Los duplicados pueden estar en cualquiera de los hijos adyacentes
        // a los separadores iguales, incluso con referencias distintas.
        const auto last = static_cast<std::size_t>(upper - page.entries.begin());
        for (std::size_t child = slot; child <= last; ++child)
            if (self(self, page.children[child]))
                return true;
        return false;
    };
    visit(visit, *tree.root);
    return trace;
}
