#pragma once
#include <Geode/Geode.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <vector>

using namespace geode::prelude;

namespace noctaly::selection {
inline std::vector<GameObject*> getSelectedObjects() {
    std::vector<GameObject*> result;
    auto* ui = EditorUI::get();
    if (!ui) return result;
    auto* selected = ui->getSelectedObjects();
    if (!selected) return result;
    for (auto* object : CCArrayExt<GameObject*>(selected)) {
        if (object) result.push_back(object);
    }
    return result;
}
}
