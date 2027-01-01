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

#include <Geode/ui/ScrollLayer.hpp>
#include <algorithm>
#include <iterator>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* menuButton(
    char const* title,
    float width,
    CCObject* target,
    SEL_MenuHandler callback
) {
    auto* sprite = ButtonSprite::create(
        title,
        width,
        true,
        "bigFont.fnt",
        "GJ_button_05.png",
        34.f,
        0.62f
    );
    if (!sprite) return nullptr;
    return CCMenuItemSpriteExtra::create(sprite, target, callback);
}
}

EditorUtilsMenu* EditorUtilsMenu::create() {
    auto* popup = new EditorUtilsMenu();
    if (popup && popup->init()) {
        popup->autorelease();
        return popup;
    }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool EditorUtilsMenu::init() {
    // Eclipse-inspired proportions: keep the window inside the actual game
    // viewport instead of using fixed dimensions that can crop on Android.
    auto const screenSize = CCDirector::sharedDirector()->getWinSize();
    float const popupWidth = std::min(500.f, screenSize.width * 0.72f);
    float const popupHeight = std::min(300.f, screenSize.height * 0.82f);
    if (!Popup::init(popupWidth, popupHeight)) return false;

    setTitle("Editor Utils");
    auto const size = m_mainLayer->getContentSize();

    // Scroll area leaves room for the title and Help control, while keeping
    // enough padding around the outside so the popup never feels cramped.
    float const scrollWidth = size.width - 38.f;
    float const scrollHeight = size.height - 82.f;
    auto* scroll = ScrollLayer::create({ scrollWidth, scrollHeight });
    if (!scroll) return false;
    scroll->ignoreAnchorPointForPosition(false);
    scroll->setAnchorPoint({ 0.f, 0.f });
    scroll->setPosition({ 19.f, 24.f });
    m_mainLayer->addChild(scroll, 2);

    struct ToolEntry {
        char const* title;
        SEL_MenuHandler callback;
    };
    ToolEntry const tools[] = {
        { "Dead-ID Cleaner", menu_selector(EditorUtilsMenu::onIdCleaner) },
        { "Toggle Heatmap", menu_selector(EditorUtilsMenu::onToggleHeatmap) },
        { "Smart Optimizer", menu_selector(EditorUtilsMenu::onOptimizer) },
        { "Beat Markers", menu_selector(EditorUtilsMenu::onBeatMarkers) },
        { "Sync Calibrator", menu_selector(EditorUtilsMenu::onSyncCalibrator) },
        { "Smart Alignment", menu_selector(EditorUtilsMenu::onSmartAlignment) },
        { "Smart Grouping", menu_selector(EditorUtilsMenu::onSmartGrouping) },
        { "ID Search/Replace", menu_selector(EditorUtilsMenu::onObjectSearchReplace) },
        { "Batch Nudge", menu_selector(EditorUtilsMenu::onBatchTransform) },
        { "Level Audit", menu_selector(EditorUtilsMenu::onLevelAudit) },
        { "Batch Rotate", menu_selector(EditorUtilsMenu::onBatchRotate) },
        { "Batch Scale", menu_selector(EditorUtilsMenu::onBatchScale) },
        { "Mirror Objects", menu_selector(EditorUtilsMenu::onObjectMirror) },
    };

    // Two columns, with larger row gaps. The scroll layer reveals the first
    // rows and lets the player swipe to the remaining tools.
    constexpr float rowHeight = 42.f;
    constexpr float rowGap = 13.f;
    constexpr float topPadding = 10.f;
    constexpr float bottomPadding = 10.f;
    constexpr float columnGap = 14.f;
    constexpr size_t columnCount = 2;
    size_t const rowCount = (std::size(tools) + columnCount - 1) / columnCount;
    float const contentHeight = topPadding + bottomPadding +
        static_cast<float>(rowCount) * rowHeight +
        static_cast<float>(rowCount - 1) * rowGap;

    scroll->m_contentLayer->setContentSize({ scrollWidth, contentHeight });

    auto* toolsMenu = CCMenu::create();
    if (!toolsMenu) return false;
    toolsMenu->setContentSize({ scrollWidth, contentHeight });
    toolsMenu->ignoreAnchorPointForPosition(false);
    toolsMenu->setAnchorPoint({ 0.f, 0.f });
    toolsMenu->setPosition({ 0.f, 0.f });
    scroll->m_contentLayer->addChild(toolsMenu);

    float const buttonWidth = (scrollWidth - columnGap) / 2.f;
    float const leftX = buttonWidth / 2.f;
    float const rightX = leftX + buttonWidth + columnGap;

    for (size_t i = 0; i < std::size(tools); ++i) {
        size_t const row = i / columnCount;
        size_t const column = i % columnCount;
        float const y = contentHeight - topPadding - rowHeight / 2.f -
            static_cast<float>(row) * (rowHeight + rowGap);
        float const x = column == 0 ? leftX : rightX;

        auto* button = menuButton(tools[i].title, buttonWidth, this, tools[i].callback);
        if (!button) return false;
        button->setPosition({ x, y });
        toolsMenu->addChild(button);
    }

    scroll->scrollToTop();

    // Keep Help visible above the scrolling tool list, like Eclipse's
    // persistent toolbar controls.
    auto* helpSprite = ButtonSprite::create(
        "?",
        34.f,
        true,
        "bigFont.fnt",
        "GJ_button_05.png",
        32.f,
        0.85f
    );
    if (!helpSprite) return false;
    auto* help = CCMenuItemSpriteExtra::create(
        helpSprite,
        this,
        menu_selector(EditorUtilsMenu::onHelp)
    );
    if (!help) return false;
    help->setID("editor-utils-help-button");
    help->setPosition({ size.width - 27.f, size.height - 24.f });

    auto* topMenu = CCMenu::create();
    if (!topMenu) return false;
    topMenu->setContentSize(size);
    topMenu->ignoreAnchorPointForPosition(false);
    topMenu->setAnchorPoint({ 0.f, 0.f });
    topMenu->setPosition({ 0.f, 0.f });
    topMenu->addChild(help);
    m_mainLayer->addChild(topMenu, 10);
    return true;
}

void EditorUtilsMenu::onIdCleaner(CCObject*) { IdCleanerPopup::create()->show(); }
void EditorUtilsMenu::onToggleHeatmap(CCObject*) {
    bool const enabled = HeatmapOverlay::toggleForCurrentEditor();
    FLAlertLayer::create(
        "Editor Heatmap",
        enabled ? "Heatmap overlay enabled." : "Heatmap overlay disabled.",
        "OK"
    )->show();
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
        "Preview batch tools first. Use Undo where available, and test on a copy of important levels.",
        "Got it"
    )->show();
}
