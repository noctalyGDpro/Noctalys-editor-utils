#include "BatchScalePopup.hpp"
#include "SelectedObjects.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* scaleButton(char const* text, CCObject* target, SEL_MenuHandler callback, float width = 94.f) {
    auto* sprite = ButtonSprite::create(text, width, true, "bigFont.fnt", "GJ_button_01.png", 27.f, 0.62f);
    return sprite ? CCMenuItemSpriteExtra::create(sprite, target, callback) : nullptr;
}
}

BatchScalePopup* BatchScalePopup::create() {
    auto* popup = new BatchScalePopup();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool BatchScalePopup::init() {
    if (!Popup::init(350.f, 270.f)) return false;
    setTitle("Batch Object Scale");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 350.f, 270.f, "Batch Object Scale", "Select the objects on the level first. This tool affects only that selection. Choose a scale multiplier, press Preview, then Apply Scale. Undo restores each selected object’s previous X/Y scale. No other objects are changed.")) return false;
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
        auto* button = scaleButton(label, this, cb, width);
        if (!button) return false;
        button->setPosition({x, y});
        menu->addChild(button);
        return true;
    };
    if (
        !add("Scale", 175.f, 150.f, menu_selector(BatchScalePopup::onCycleFactor)) ||
        !add("Preview", 90.f, 95.f, menu_selector(BatchScalePopup::onPreview), 108.f) ||
        !add("Apply Scale", 255.f, 95.f, menu_selector(BatchScalePopup::onApply), 128.f) ||
        !add("Undo", 175.f, 42.f, menu_selector(BatchScalePopup::onUndo), 82.f)) return false;

    m_mainLayer->addChild(menu);
    refresh();
    return true;
}

void BatchScalePopup::scan() {
    m_targets.clear();
    m_targets = noctaly::selection::getSelectedObjects();
    m_previewReady = true;
}

void BatchScalePopup::refresh() {
    if (!m_info) return;
    std::ostringstream out;
    out << "Currently selected: " << noctaly::selection::getSelectedObjects().size() << " objects"
        << "\nScale multiplier: " << m_factor << "x"
        << "\nPreviewed selection: " << m_targets.size()
        << "\nUniform scaling preserves each object's proportions.";
    m_info->setString(out.str().c_str());
}

void BatchScalePopup::onCycleFactor(CCObject*) {
    m_factor = m_factor == 1.25f ? 0.75f : (m_factor == 0.75f ? 1.5f : 1.25f);
    m_previewReady = false; m_targets.clear(); refresh();
}
void BatchScalePopup::onPreview(CCObject*) {
    scan(); refresh();
    FLAlertLayer::create("Scale Preview", ("Captured " + std::to_string(m_targets.size()) + " selected objects. Nothing changed yet.").c_str(), "OK")->show();
}
void BatchScalePopup::onApply(CCObject*) {
    if (!m_previewReady) {
        FLAlertLayer::create("Preview Required", "Preview the selected objects before applying scale.", "OK")->show();
        return;
    }
    if (m_targets.empty()) {
        FLAlertLayer::create("Batch Scale", "No selected objects found.", "OK")->show();
        return;
    }
    m_undo.clear();
    for (auto* object : m_targets) {
        if (!object) continue;
        m_undo.push_back({object, object->getScaleX(), object->getScaleY()});
        object->setScaleX(object->getScaleX() * m_factor);
        object->setScaleY(object->getScaleY() * m_factor);
    }
    m_previewReady = false;
    auto count = m_undo.size();
    m_targets.clear();
    refresh();
    FLAlertLayer::create("Batch Scale", ("Scaled " + std::to_string(count) + " objects by " + std::to_string(m_factor) + "x.").c_str(), "OK")->show();
}
void BatchScalePopup::onUndo(CCObject*) {
    if (m_undo.empty()) {
        FLAlertLayer::create("Undo", "No scale change to undo.", "OK")->show();
        return;
    }
    for (auto const& item : m_undo) if (item.object) {
        item.object->setScaleX(item.x);
        item.object->setScaleY(item.y);
    }
    m_undo.clear(); m_targets.clear(); m_previewReady = false; refresh();
    FLAlertLayer::create("Undo", "Previous scales restored.", "OK")->show();
}
