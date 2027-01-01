#include "ObjectMirrorPopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* mirrorButton(char const* text, CCObject* target, SEL_MenuHandler callback, float width = 94.f) {
    auto* sprite = ButtonSprite::create(text, width, true, "bigFont.fnt", "GJ_button_01.png", 27.f, 0.62f);
    return sprite ? CCMenuItemSpriteExtra::create(sprite, target, callback) : nullptr;
}
}

ObjectMirrorPopup* ObjectMirrorPopup::create() {
    auto* popup = new ObjectMirrorPopup();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool ObjectMirrorPopup::init() {
    if (!Popup::init(350.f, 270.f)) return false;
    setTitle("Object Position Mirror");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 350.f, 270.f, "Object Position Mirror", "Choose a target Object ID and mirror axis. Preview the matches, then Mirror to reflect their positions around the average center line. Undo restores positions. Sprite artwork is not flipped.")) return false;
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
        auto* button = mirrorButton(label, this, cb, width);
        if (!button) return false;
        button->setPosition({x, y});
        menu->addChild(button);
        return true;
    };
    if (!add("ID -", 75.f, 150.f, menu_selector(ObjectMirrorPopup::onIDDown)) ||
        !add("ID +", 275.f, 150.f, menu_selector(ObjectMirrorPopup::onIDUp)) ||
        !add("Axis", 175.f, 150.f, menu_selector(ObjectMirrorPopup::onToggleAxis)) ||
        !add("Preview", 90.f, 95.f, menu_selector(ObjectMirrorPopup::onPreview), 108.f) ||
        !add("Mirror", 255.f, 95.f, menu_selector(ObjectMirrorPopup::onApply), 128.f) ||
        !add("Undo", 175.f, 42.f, menu_selector(ObjectMirrorPopup::onUndo), 82.f)) return false;

    m_mainLayer->addChild(menu);
    refresh();
    return true;
}

void ObjectMirrorPopup::scan() {
    m_targets.clear();
    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) return;
    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (object && object->m_objectID == m_objectID) m_targets.push_back(object);
    }
    m_previewReady = true;
}

void ObjectMirrorPopup::refresh() {
    if (!m_info) return;
    std::ostringstream out;
    out << "Target Object ID: " << m_objectID
        << "\nMirror axis: " << (m_horizontal ? "Vertical line (left/right)" : "Horizontal line (up/down)")
        << "\nPreview matches: " << m_targets.size()
        << "\nMirrors positions around the matching objects' center.";
    m_info->setString(out.str().c_str());
}

void ObjectMirrorPopup::onIDDown(CCObject*) { m_objectID = std::max(1, m_objectID - 1); m_previewReady = false; m_targets.clear(); refresh(); }
void ObjectMirrorPopup::onIDUp(CCObject*) { m_objectID = std::min(99999, m_objectID + 1); m_previewReady = false; m_targets.clear(); refresh(); }
void ObjectMirrorPopup::onToggleAxis(CCObject*) { m_horizontal = !m_horizontal; m_previewReady = false; m_targets.clear(); refresh(); }
void ObjectMirrorPopup::onPreview(CCObject*) {
    scan(); refresh();
    FLAlertLayer::create("Mirror Preview", ("Found " + std::to_string(m_targets.size()) + " matching objects. Nothing changed yet.").c_str(), "OK")->show();
}
void ObjectMirrorPopup::onApply(CCObject*) {
    if (!m_previewReady) {
        FLAlertLayer::create("Preview Required", "Preview the matching objects before mirroring.", "OK")->show();
        return;
    }
    if (m_targets.size() < 2) {
        FLAlertLayer::create("Object Mirror", "At least two matching objects are needed.", "OK")->show();
        return;
    }
    float center = 0.f;
    for (auto* object : m_targets) if (object) {
        auto const p = object->getPosition();
        center += m_horizontal ? p.x : p.y;
    }
    center /= static_cast<float>(m_targets.size());
    m_undo.clear();
    for (auto* object : m_targets) if (object) {
        auto const p = object->getPosition();
        m_undo.push_back({object, p});
        if (m_horizontal) object->setPosition({2.f * center - p.x, p.y});
        else object->setPosition({p.x, 2.f * center - p.y});
    }
    m_previewReady = false;
    auto count = m_undo.size();
    m_targets.clear();
    refresh();
    FLAlertLayer::create("Object Mirror", ("Mirrored the positions of " + std::to_string(count) + " objects. Sprite orientation is unchanged.").c_str(), "OK")->show();
}
void ObjectMirrorPopup::onUndo(CCObject*) {
    if (m_undo.empty()) {
        FLAlertLayer::create("Undo", "No mirror operation to undo.", "OK")->show();
        return;
    }
    for (auto const& item : m_undo) if (item.first) item.first->setPosition(item.second);
    m_undo.clear(); m_targets.clear(); m_previewReady = false; refresh();
    FLAlertLayer::create("Undo", "Previous positions restored.", "OK")->show();
}
