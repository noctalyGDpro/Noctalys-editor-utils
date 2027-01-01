#include "BatchRotatePopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* rotateButton(char const* text, CCObject* target, SEL_MenuHandler callback, float width = 94.f) {
    auto* sprite = ButtonSprite::create(text, width, true, "bigFont.fnt", "GJ_button_05.png", 27.f, 0.62f);
    return sprite ? CCMenuItemSpriteExtra::create(sprite, target, callback) : nullptr;
}
}

BatchRotatePopup* BatchRotatePopup::create() {
    auto* popup = new BatchRotatePopup();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool BatchRotatePopup::init() {
    if (!Popup::init(350.f, 270.f)) return false;
    setTitle("Batch Object Rotation");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 350.f, 270.f, "Batch Object Rotation", "Choose a target Object ID and rotation step. Preview the matching objects before Apply Rotation. Undo restores the previous rotations. The tool affects every matching object, not just the current selection.")) return false;
    m_info = CCLabelBMFont::create("", "chatFont.fnt");
    if (!m_info) return false;
    m_info->setPosition({175.f, 208.f});
    m_info->setScale(0.55f);
    m_info->setAlignment(kCCTextAlignmentCenter);
    m_mainLayer->addChild(m_info);

    auto* menu = CCMenu::create();
    if (!menu) return false;
    menu->setPosition({0.f, 0.f});
    auto add = [&](char const* label, float x, float y, SEL_MenuHandler cb, float width = 94.f) {
        auto* button = rotateButton(label, this, cb, width);
        if (!button) return false;
        button->setPosition({x, y});
        menu->addChild(button);
        return true;
    };
    if (!add("ID -", 75.f, 150.f, menu_selector(BatchRotatePopup::onIDDown)) ||
        !add("ID +", 275.f, 150.f, menu_selector(BatchRotatePopup::onIDUp)) ||
        !add("Angle", 175.f, 150.f, menu_selector(BatchRotatePopup::onCycleStep)) ||
        !add("Preview", 90.f, 95.f, menu_selector(BatchRotatePopup::onPreview), 108.f) ||
        !add("Apply Rotation", 255.f, 95.f, menu_selector(BatchRotatePopup::onApply), 128.f) ||
        !add("Undo", 175.f, 42.f, menu_selector(BatchRotatePopup::onUndo), 82.f)) return false;

    m_mainLayer->addChild(menu);
    refresh();
    return true;
}

void BatchRotatePopup::scan() {
    m_targets.clear();
    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) return;
    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (object && object->m_objectID == m_objectID) m_targets.push_back(object);
    }
    m_previewReady = true;
}

void BatchRotatePopup::refresh() {
    if (!m_info) return;
    std::ostringstream out;
    out << "Target Object ID: " << m_objectID
        << "\nRotation step: +" << m_step << " degrees"
        << "\nPreview matches: " << m_targets.size()
        << "\nPreview before applying. Undo restores previous rotations.";
    m_info->setString(out.str().c_str());
}

void BatchRotatePopup::onIDDown(CCObject*) { m_objectID = std::max(1, m_objectID - 1); m_previewReady = false; m_targets.clear(); refresh(); }
void BatchRotatePopup::onIDUp(CCObject*) { m_objectID = std::min(99999, m_objectID + 1); m_previewReady = false; m_targets.clear(); refresh(); }
void BatchRotatePopup::onCycleStep(CCObject*) {
    m_step = m_step == 15.f ? 30.f : (m_step == 30.f ? 45.f : 15.f);
    m_previewReady = false; m_targets.clear(); refresh();
}
void BatchRotatePopup::onPreview(CCObject*) {
    scan(); refresh();
    FLAlertLayer::create("Rotation Preview", ("Found " + std::to_string(m_targets.size()) + " matching objects. Nothing changed yet.").c_str(), "OK")->show();
}
void BatchRotatePopup::onApply(CCObject*) {
    if (!m_previewReady) {
        FLAlertLayer::create("Preview Required", "Preview the matching objects before applying rotation.", "OK")->show();
        return;
    }
    if (m_targets.empty()) {
        FLAlertLayer::create("Batch Rotation", "No matching objects found.", "OK")->show();
        return;
    }
    m_undo.clear();
    for (auto* object : m_targets) {
        if (!object) continue;
        m_undo.push_back({object, object->getRotation()});
        object->setRotation(object->getRotation() + m_step);
    }
    m_previewReady = false;
    auto count = m_undo.size();
    m_targets.clear();
    refresh();
    FLAlertLayer::create("Batch Rotation", ("Rotated " + std::to_string(count) + " objects by " + std::to_string(static_cast<int>(m_step)) + " degrees.").c_str(), "OK")->show();
}
void BatchRotatePopup::onUndo(CCObject*) {
    if (m_undo.empty()) {
        FLAlertLayer::create("Undo", "No rotation change to undo.", "OK")->show();
        return;
    }
    for (auto const& item : m_undo) if (item.first) item.first->setRotation(item.second);
    m_undo.clear(); m_targets.clear(); m_previewReady = false; refresh();
    FLAlertLayer::create("Undo", "Previous rotations restored.", "OK")->show();
}
