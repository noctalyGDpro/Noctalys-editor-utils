#include "EditorUtilsMenu.hpp"
#include "IdCleanerPopup.hpp"
#include "HeatmapOverlay.hpp"
#include "OptimizerPopup.hpp"
#include "BeatMarkerTool.hpp"
#include "SyncCalibratorPopup.hpp"
#include "SmartAlignmentPopup.hpp"
#include "SmartGroupingPopup.hpp"
#include "ObjectSearchReplacePopup.hpp"
#include "BatchTransformPopup.hpp"
#include "LevelAuditPopup.hpp"
#include "BatchRotatePopup.hpp"
#include "BatchScalePopup.hpp"
#include "ObjectMirrorPopup.hpp"

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* menuButton(char const* title, CCObject* target, SEL_MenuHandler callback, char const* frame = "GJ_button_05.png") {
    auto* sprite = ButtonSprite::create(title, 144.f, true, "bigFont.fnt", frame, 30.f, 0.66f);
    if (!sprite) return nullptr;
    return CCMenuItemSpriteExtra::create(sprite, target, callback);
}
}

EditorUtilsMenu* EditorUtilsMenu::create() {
    auto* popup = new EditorUtilsMenu();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool EditorUtilsMenu::init() {
    if (!Popup::init(340.f, 315.f)) return false;
    setTitle("Editor Utils");

    auto* menu = CCMenu::create();
    if (!menu) return false;
    menu->setPosition({0.f, 0.f});

    auto add = [&](char const* title, float x, float y, SEL_MenuHandler callback) {
        auto* button = menuButton(title, this, callback);
        if (!button) return false;
        button->setPosition({x, y});
        menu->addChild(button);
        return true;
    };

    // Two-column layout keeps all 13 tools readable without shrinking the buttons.
    if (!add("Dead-ID Cleaner", 85.f, 224.f, menu_selector(EditorUtilsMenu::onIdCleaner)) ||
        !add("Toggle Heatmap", 255.f, 224.f, menu_selector(EditorUtilsMenu::onToggleHeatmap)) ||
        !add("Smart Optimizer", 85.f, 193.f, menu_selector(EditorUtilsMenu::onOptimizer)) ||
        !add("Beat Markers", 255.f, 193.f, menu_selector(EditorUtilsMenu::onBeatMarkers)) ||
        !add("Sync Calibrator", 85.f, 162.f, menu_selector(EditorUtilsMenu::onSyncCalibrator)) ||
        !add("Smart Alignment", 255.f, 162.f, menu_selector(EditorUtilsMenu::onSmartAlignment)) ||
        !add("Smart Grouping", 85.f, 131.f, menu_selector(EditorUtilsMenu::onSmartGrouping)) ||
        !add("ID Search/Replace", 255.f, 131.f, menu_selector(EditorUtilsMenu::onObjectSearchReplace)) ||
        !add("Batch Nudge", 85.f, 100.f, menu_selector(EditorUtilsMenu::onBatchTransform)) ||
        !add("Level Audit", 255.f, 100.f, menu_selector(EditorUtilsMenu::onLevelAudit)) ||
        !add("Batch Rotate", 85.f, 69.f, menu_selector(EditorUtilsMenu::onBatchRotate)) ||
        !add("Batch Scale", 255.f, 69.f, menu_selector(EditorUtilsMenu::onBatchScale)) ||
        !add("Mirror Objects", 170.f, 38.f, menu_selector(EditorUtilsMenu::onObjectMirror))) {
        return false;
    }

    m_mainLayer->addChild(menu);

    // Help sits near the popup close control.
    auto* helpSprite = ButtonSprite::create("?", 34.f, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.8f);
    if (!helpSprite) return false;
    auto* help = CCMenuItemSpriteExtra::create(helpSprite, this, menu_selector(EditorUtilsMenu::onHelp));
    if (!help) return false;
    help->setPosition({296.f, 278.f});
    auto* helpMenu = CCMenu::create();
    if (!helpMenu) return false;
    helpMenu->setPosition({0.f, 0.f});
    helpMenu->addChild(help);
    m_mainLayer->addChild(helpMenu, 10);
    return true;
}

void EditorUtilsMenu::onIdCleaner(CCObject*) { IdCleanerPopup::create()->show(); }
void EditorUtilsMenu::onToggleHeatmap(CCObject*) {
    bool const enabled = HeatmapOverlay::toggleForCurrentEditor();
    FLAlertLayer::create("Editor Heatmap", enabled ? "Heatmap overlay enabled." : "Heatmap overlay disabled.", "OK")->show();
}
void EditorUtilsMenu::onOptimizer(CCObject*) { OptimizerPopup::create()->show(); }
void EditorUtilsMenu::onBeatMarkers(CCObject*) { BeatMarkerTool::create()->show(); }
void EditorUtilsMenu::onSyncCalibrator(CCObject*) { SyncCalibratorPopup::create()->show(); }
void EditorUtilsMenu::onSmartAlignment(CCObject*) { SmartAlignmentPopup::create()->show(); }
void EditorUtilsMenu::onSmartGrouping(CCObject*) { SmartGroupingPopup::create()->show(); }
void EditorUtilsMenu::onObjectSearchReplace(CCObject*) { ObjectSearchReplacePopup::create()->show(); }
void EditorUtilsMenu::onBatchTransform(CCObject*) { BatchTransformPopup::create()->show(); }
void EditorUtilsMenu::onLevelAudit(CCObject*) { LevelAuditPopup::create()->show(); }
void EditorUtilsMenu::onBatchRotate(CCObject*) { BatchRotatePopup::create()->show(); }
void EditorUtilsMenu::onBatchScale(CCObject*) { BatchScalePopup::create()->show(); }
void EditorUtilsMenu::onObjectMirror(CCObject*) { ObjectMirrorPopup::create()->show(); }

void EditorUtilsMenu::onHelp(CCObject*) {
    FLAlertLayer::create(
        "Editor Utils Guide",
        "<cy>Dead-ID Cleaner</c>: scans for unused or broken group/item references and offers cleanup where supported.\n\n"
        "<cy>Heatmap Overlay</c>: displays a temporary visual overlay to inspect object density and overdraw.\n\n"
        "<cy>Smart Optimizer</c>: finds exact-transform duplicate candidates and lets you mark extra copies High Detail; it does not delete objects.\n\n"
        "<cy>Beat Markers</c>: draws temporary beat guide lines using BPM and offset settings.\n\n"
        "<cy>Sync Calibrator</c>: adjusts a preview offset in milliseconds. It does not change actual song playback.\n\n"
        "<cy>Smart Alignment</c>: aligns selected object center positions and distributes them evenly.\n\n"
        "<cy>Smart Grouping</c>: creates temporary groups from selected objects and moves group members together.\n\n"
        "<cy>ID Search/Replace</c>: previews objects with a chosen Object ID, replaces matching IDs, and supports undo.\n\n"
        "<cy>Batch Nudge</c>: moves every object with a chosen Object ID by a small position step.\n\n"
        "<cy>Level Audit</c>: read-only report of object counts, common IDs, and position bounds.\n\n"
        "<cy>Batch Rotate</c>: adds a chosen rotation amount to every object with the target Object ID.\n\n"
        "<cy>Batch Scale</c>: uniformly scales every object with the target Object ID.\n\n"
        "<cy>Mirror Objects</c>: mirrors matching object positions around their shared center line. Sprite orientation is unchanged.\n\n"
        "Preview destructive batch tools first. Use Undo where available, and test on a copy of important levels.",
        "Got it"
    )->show();
}
