#include "EditorUtilsMenu.hpp"
#include "ToolHelp.hpp"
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
#include <string>

using namespace geode::prelude;

namespace {
// Kept for the lifetime of the game process so the Heatmap checkmark is
// restored whenever the Editor Utils popup is closed and reopened.
bool g_heatmapEnabled = false;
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
    auto const screenSize = CCDirector::sharedDirector()->getWinSize();
    float const popupWidth = std::min(445.f, screenSize.width * 0.76f);
    float const popupHeight = std::min(235.f, screenSize.height * 0.70f);
    if (!Popup::init(popupWidth, popupHeight)) return false;

    setTitle("Editor Utils");
    auto const size = m_mainLayer->getContentSize();

    float const scrollWidth = size.width - 36.f;
    float const scrollHeight = size.height - 65.f;
    auto* scroll = ScrollLayer::create({ scrollWidth, scrollHeight });
    if (!scroll) return false;
    scroll->ignoreAnchorPointForPosition(false);
    scroll->setAnchorPoint({ 0.f, 0.f });
    scroll->setPosition({ 18.f, 25.f });
    m_mainLayer->addChild(scroll, 2);

    struct ToolEntry {
        char const* title;
        SEL_MenuHandler callback;
    };
    ToolEntry const tools[] = {
        { "ID Cleaner", menu_selector(EditorUtilsMenu::onIdCleaner) },
        { "Heatmap", menu_selector(EditorUtilsMenu::onToggleHeatmap) },
        { "Optimizer", menu_selector(EditorUtilsMenu::onOptimizer) },
        { "Beat Markers", menu_selector(EditorUtilsMenu::onBeatMarkers) },
        { "Sync Calibrator", menu_selector(EditorUtilsMenu::onSyncCalibrator) },
        { "Smart Align", menu_selector(EditorUtilsMenu::onSmartAlignment) },
        { "Smart Group", menu_selector(EditorUtilsMenu::onSmartGrouping) },
        { "ID Replace", menu_selector(EditorUtilsMenu::onObjectSearchReplace) },
        { "Batch Nudge", menu_selector(EditorUtilsMenu::onBatchTransform) },
        { "Level Audit", menu_selector(EditorUtilsMenu::onLevelAudit) },
        { "Batch Rotate", menu_selector(EditorUtilsMenu::onBatchRotate) },
        { "Batch Scale", menu_selector(EditorUtilsMenu::onBatchScale) },
        { "Mirror", menu_selector(EditorUtilsMenu::onObjectMirror) },
    };

    constexpr float rowHeight = 34.f;
    constexpr float rowGap = 14.f;
    constexpr float topPadding = 10.f;
    constexpr float bottomPadding = 10.f;
    constexpr float columnGap = 12.f;
    constexpr size_t columnCount = 2;
    size_t const rowCount = (std::size(tools) + columnCount - 1) / columnCount;
    float const contentHeight = topPadding + bottomPadding +
        static_cast<float>(rowCount) * rowHeight +
        static_cast<float>(rowCount - 1) * rowGap;

    scroll->m_contentLayer->setContentSize({ scrollWidth, contentHeight });

    auto* toolsMenu = CCMenu::create();
    auto* toolLabels = CCNode::create();
    if (!toolsMenu || !toolLabels) return false;
    toolsMenu->setContentSize({ scrollWidth, contentHeight });
    toolsMenu->ignoreAnchorPointForPosition(false);
    toolsMenu->setAnchorPoint({ 0.f, 0.f });
    toolsMenu->setPosition({ 0.f, 0.f });
    toolLabels->setContentSize({ scrollWidth, contentHeight });
    toolLabels->ignoreAnchorPointForPosition(false);
    toolLabels->setAnchorPoint({ 0.f, 0.f });
    toolLabels->setPosition({ 0.f, 0.f });
    scroll->m_contentLayer->addChild(toolLabels, 1);
    scroll->m_contentLayer->addChild(toolsMenu, 2);

    float const columnWidth = (scrollWidth - columnGap) / 2.f;
    float const leftX = columnWidth / 2.f;
    float const rightX = leftX + columnWidth + columnGap;

    for (size_t i = 0; i < std::size(tools); ++i) {
        size_t const row = i / columnCount;
        size_t const column = i % columnCount;
        float const y = contentHeight - topPadding - rowHeight / 2.f -
            static_cast<float>(row) * (rowHeight + rowGap);
        float const cellX = column == 0 ? leftX : rightX;

        CCMenuItem* control = nullptr;
        if (i == 1) {
            auto* heatmapToggle = CCMenuItemToggler::createWithStandardSprites(
                this, tools[i].callback, 0.85f
            );
            if (!heatmapToggle) return false;
            heatmapToggle->toggle(g_heatmapEnabled);
            control = heatmapToggle;
        }
        else {
            // Use Geometry Dash's actual options gear sprite. Font glyphs such as
            // Unicode ⚙ are not consistently present in GD bitmap fonts.
            auto* gearButton = ButtonSprite::create(
                "", 30.f, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.62f
            );
            auto* gearIcon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
            if (!gearButton || !gearIcon) return false;
            gearIcon->setScale(0.42f);
            gearIcon->setPosition({ gearButton->getContentSize().width / 2.f,
                                    gearButton->getContentSize().height / 2.f });
            gearButton->addChild(gearIcon, 5);
            control = CCMenuItemSpriteExtra::create(gearButton, this, tools[i].callback);
            if (!control) return false;
        }

        control->setPosition({ cellX - columnWidth / 2.f + 17.f, y });
        control->setID(std::string(i == 1 ? "editor-utils-heatmap-toggle-" : "editor-utils-settings-") + std::to_string(i));
        toolsMenu->addChild(control);

        auto* label = CCLabelBMFont::create(tools[i].title, "bigFont.fnt");
        if (!label) return false;
        label->setAnchorPoint({ 0.f, 0.5f });
        label->setScale(0.46f);
        label->setColor(ccc3(255, 255, 255));
        label->setPosition({ cellX - columnWidth / 2.f + 42.f, y });
        toolLabels->addChild(label);

        if (i == 1) {
            auto* help = noctaly::ui::makeToolHelpButton(
                m_mainLayer,
                "Heatmap Overlay",
                "The Heatmap is a temporary density overlay. Green cells are less dense, yellow cells are moderate, and red cells are denser. Blue dots indicate positive Z-order stacking. Tap the checkmark to turn the overlay on or off."
            );
            if (!help) return false;
            help->setPosition({ cellX + columnWidth / 2.f - 15.f, y });
            toolsMenu->addChild(help);
        }
    }

    scroll->scrollToTop();
    return true;
}

void EditorUtilsMenu::onIdCleaner(CCObject*) { IdCleanerPopup::create()->show(); }
void EditorUtilsMenu::onToggleHeatmap(CCObject*) {
    bool const enabled = HeatmapOverlay::toggleForCurrentEditor();
    g_heatmapEnabled = enabled;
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
