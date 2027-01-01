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

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* menuButton(char const* title, CCObject* target, SEL_MenuHandler cb, char const* frame) {
    auto* sprite = ButtonSprite::create(title, 144.f, true, "bigFont.fnt", frame, 30.f, 0.66f);
    if (!sprite) return nullptr;
    return CCMenuItemSpriteExtra::create(sprite, target, cb);
}
}

EditorUtilsMenu* EditorUtilsMenu::create() {
    auto* popup = new EditorUtilsMenu();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool EditorUtilsMenu::init() {
    if (!Popup::init(320.f, 285.f)) return false;
    setTitle("Editor Utils");

    auto* menu = CCMenu::create();
    if (!menu) return false;
    auto add = [&](char const* title, SEL_MenuHandler cb, char const* frame = "GJ_button_05.png") {
        auto* b = menuButton(title, this, cb, frame);
        if (!b) return false;
        menu->addChild(b);
        return true;
    };
    if (!add("Dead-ID Cleaner", menu_selector(EditorUtilsMenu::onIdCleaner)) ||
        !add("Toggle Heatmap", menu_selector(EditorUtilsMenu::onToggleHeatmap)) ||
        !add("Smart Optimizer", menu_selector(EditorUtilsMenu::onOptimizer)) ||
        !add("Beat Markers", menu_selector(EditorUtilsMenu::onBeatMarkers)) ||
        !add("Sync Calibrator", menu_selector(EditorUtilsMenu::onSyncCalibrator)) ||
        !add("Smart Alignment", menu_selector(EditorUtilsMenu::onSmartAlignment)) ||
        !add("Smart Grouping", menu_selector(EditorUtilsMenu::onSmartGrouping)) ||
        !add("ID Search/Replace", menu_selector(EditorUtilsMenu::onObjectSearchReplace)) ||
        !add("Batch Nudge", menu_selector(EditorUtilsMenu::onBatchTransform)) ||
        !add("Level Audit", menu_selector(EditorUtilsMenu::onLevelAudit))) return false;

    menu->setContentSize({190.f, 238.f});
    menu->setLayout(AxisLayout::create(Axis::Column)->setGap(7.f)->setAutoScale(true)
        ->setAxisAlignment(AxisAlignment::Center)->setCrossAxisAlignment(AxisAlignment::Center));
    menu->updateLayout();
    menu->setPosition({160.f, 137.f});
    m_mainLayer->addChild(menu);

    auto* helpSprite = ButtonSprite::create("?", 34.f, true, "bigFont.fnt", "GJ_button_05.png", 24.f, 0.8f);
    if (!helpSprite) return false;
    auto* help = CCMenuItemSpriteExtra::create(helpSprite, this, menu_selector(EditorUtilsMenu::onHelp));
    if (!help) return false;
    help->setPosition({276.f, 242.f});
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
void EditorUtilsMenu::onHelp(CCObject*) {
    FLAlertLayer::create(
        "Editor Utils Guide",
        "<cy>Dead-ID Cleaner</c>: scans for unused or broken group/item references and offers safe cleanup where supported.\n\n"
        "<cy>Heatmap Overlay</c>: displays a temporary visual overlay to help inspect object density/overdraw.\n\n"
        "<cy>Smart Optimizer</c>: finds exact-transform duplicate candidates and lets you mark extra copies High Detail; it does not delete objects.\n\n"
        "<cy>Beat Markers</c>: draws temporary beat/transient guide lines using BPM and offset settings.\n\n"
        "<cy>Sync Calibrator</c>: adjusts a preview offset in milliseconds, with small/large nudges and session save/restore. It does not change actual song playback.\n\n"
        "<cy>Smart Alignment</c>: select objects, align their center positions, distribute spacing, and undo the last change.\n\n"
        "<cy>Smart Grouping</c>: create temporary groups from selected objects, select or ungroup the active group, and nudge its objects together. Groups last for the current editor session.\n\n"
        "<cy>ID Search/Replace</c>: preview objects with a chosen object ID, replace matching IDs, and undo the latest replacement. Group and color IDs are not changed.\n\n"
        "Tap a feature button to open it. Close a tool to return to this menu.",
        "Got it"
    )->show();
}
