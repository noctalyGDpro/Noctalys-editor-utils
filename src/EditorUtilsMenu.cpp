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
#include <string>

using namespace geode::prelude;

namespace {
struct HelpEntry {
    char const* title;
    char const* description;
};

static HelpEntry const HELP_ENTRIES[] = {
    { "Dead-ID Cleaner", "Scans the level for unused or broken group and item references, then offers cleanup where supported." },
    { "Heatmap Overlay", "Shows a temporary visual overlay that helps you spot dense object areas and possible overdraw." },
    { "Smart Optimizer", "Finds exact-transform duplicate candidates and lets you mark extra copies as High Detail. It does not delete objects." },
    { "Beat Markers", "Creates temporary beat guide lines using your BPM and song offset settings." },
    { "Sync Calibrator", "Adjusts a preview offset in milliseconds. It does not change the actual song playback." },
    { "Smart Alignment", "Aligns selected object center positions and can distribute selected objects evenly." },
    { "Smart Grouping", "Creates temporary groups from selected objects so you can select, ungroup, and move their members together." },
    { "ID Search/Replace", "Previews objects with a chosen Object ID, replaces matching IDs, and supports undo." },
    { "Batch Nudge", "Moves every object with a chosen Object ID by a small position step. Preview before applying." },
    { "Level Audit", "Shows a read-only report with object counts, common IDs, and the level's position bounds." },
    { "Batch Rotate", "Adds a chosen rotation amount to every object with the target Object ID." },
    { "Batch Scale", "Uniformly scales every object with the target Object ID." },
    { "Mirror Objects", "Mirrors matching object positions around their shared center line. Sprite orientation is unchanged." }
};

constexpr size_t HELP_ENTRY_COUNT = sizeof(HELP_ENTRIES) / sizeof(HELP_ENTRIES[0]);

CCMenuItemSpriteExtra* arrowButton(char const* arrow, CCObject* target, SEL_MenuHandler callback) {
    auto* sprite = ButtonSprite::create(
        arrow,
        38.f,
        true,
        "bigFont.fnt",
        "GJ_button_05.png",
        28.f,
        0.75f
    );
    return sprite ? CCMenuItemSpriteExtra::create(sprite, target, callback) : nullptr;
}

class EditorUtilsHelpPopup final : public Popup {
public:
    static EditorUtilsHelpPopup* create() {
        auto* popup = new EditorUtilsHelpPopup();
        if (popup && popup->init()) {
            popup->autorelease();
            return popup;
        }
        CC_SAFE_DELETE(popup);
        return nullptr;
    }

protected:
    bool init() override {
        auto const screen = CCDirector::sharedDirector()->getWinSize();
        float const popupWidth = std::min(360.f, screen.width * 0.72f);
        float const popupHeight = std::min(205.f, screen.height * 0.72f);
        if (!Popup::init(popupWidth, popupHeight)) return false;

        setTitle("Feature Guide");
        auto const size = m_mainLayer->getContentSize();

        m_heading = CCLabelTTF::create("", "Arial", 19.f);
        if (!m_heading) return false;
        m_heading->setColor({ 255, 235, 70 });
        m_heading->setPosition({ size.width / 2.f, size.height - 48.f });
        m_mainLayer->addChild(m_heading, 5);

        auto const bodyWidth = std::max(120.f, size.width - 100.f);
        m_description = CCLabelTTF::create(
            "",
            "Arial",
            16.f,
            CCSizeMake(bodyWidth, std::max(60.f, size.height - 104.f)),
            kCCTextAlignmentCenter,
            kCCVerticalTextAlignmentCenter
        );
        if (!m_description) return false;
        m_description->setColor({ 245, 240, 248 });
        m_description->setPosition({ size.width / 2.f, size.height / 2.f - 3.f });
        m_mainLayer->addChild(m_description, 5);

        m_pageLabel = CCLabelTTF::create("", "Arial", 12.f);
        if (!m_pageLabel) return false;
        m_pageLabel->setColor({ 230, 210, 235 });
        m_pageLabel->setPosition({ size.width / 2.f, 22.f });
        m_mainLayer->addChild(m_pageLabel, 5);

        auto* controls = CCMenu::create();
        if (!controls) return false;
        controls->setPosition({ 0.f, 0.f });
        controls->setContentSize(size);
        controls->ignoreAnchorPointForPosition(false);
        controls->setAnchorPoint({ 0.f, 0.f });
        m_mainLayer->addChild(controls, 10);

        auto* previous = arrowButton("<", this, menu_selector(EditorUtilsHelpPopup::onPrevious));
        auto* next = arrowButton(">", this, menu_selector(EditorUtilsHelpPopup::onNext));
        if (!previous || !next) return false;
        previous->setPosition({ 26.f, size.height / 2.f });
        next->setPosition({ size.width - 26.f, size.height / 2.f });
        controls->addChild(previous);
        controls->addChild(next);

        refreshPage();
        return true;
    }

private:
    size_t m_page = 0;
    CCLabelTTF* m_heading = nullptr;
    CCLabelTTF* m_description = nullptr;
    CCLabelTTF* m_pageLabel = nullptr;

    void refreshPage() {
        if (!m_heading || !m_description || !m_pageLabel) return;
        m_heading->setString(HELP_ENTRIES[m_page].title);
        m_description->setString(HELP_ENTRIES[m_page].description);
        auto const pageText = std::to_string(m_page + 1) + " / " + std::to_string(HELP_ENTRY_COUNT);
        m_pageLabel->setString(pageText.c_str());
    }

    void onPrevious(CCObject*) {
        m_page = (m_page + HELP_ENTRY_COUNT - 1) % HELP_ENTRY_COUNT;
        refreshPage();
    }

    void onNext(CCObject*) {
        m_page = (m_page + 1) % HELP_ENTRY_COUNT;
        refreshPage();
    }
};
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
    // A more compact Eclipse-like shell. Keep the frame well inside the
    // viewport; only the tool list scrolls, while Help remains pinned.
    auto const screenSize = CCDirector::sharedDirector()->getWinSize();
    float const popupWidth = std::min(445.f, screenSize.width * 0.76f);
    float const popupHeight = std::min(235.f, screenSize.height * 0.70f);
    if (!Popup::init(popupWidth, popupHeight)) return false;

    setTitle("Editor Utils");
    auto const size = m_mainLayer->getContentSize();

    float const scrollWidth = size.width - 36.f;
    float const scrollHeight = size.height - 92.f;
    auto* scroll = ScrollLayer::create({ scrollWidth, scrollHeight });
    if (!scroll) return false;
    scroll->ignoreAnchorPointForPosition(false);
    scroll->setAnchorPoint({ 0.f, 0.f });
    scroll->setPosition({ 18.f, 36.f });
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

    constexpr float rowHeight = 34.f;
    constexpr float rowGap = 18.f;
    constexpr float topPadding = 12.f;
    constexpr float bottomPadding = 12.f;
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

        // Use Geometry Dash's native square check toggler for the Eclipse-like
        // active/selected indicator, with the tool name alongside it.
        auto* toggle = CCMenuItemToggler::createWithStandardSprites(
            this,
            tools[i].callback,
            0.85f
        );
        if (!toggle) return false;
        toggle->setPosition({ cellX - columnWidth / 2.f + 17.f, y });
        toggle->setID(std::string("editor-utils-toggle-") + std::to_string(i));
        toolsMenu->addChild(toggle);

        auto* label = CCLabelBMFont::create(tools[i].title, "bigFont.fnt");
        if (!label) return false;
        label->setAnchorPoint({ 0.f, 0.5f });
        label->setScale(0.54f);
        label->setPosition({ cellX - columnWidth / 2.f + 42.f, y });
        toolLabels->addChild(label);
    }

    scroll->scrollToTop();

    // Keep the Help button visible above the scrolling list.
    auto* helpSprite = ButtonSprite::create(
        "?",
        34.f,
        true,
        "bigFont.fnt",
        "GJ_button_05.png",
        30.f,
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
    help->setPosition({ size.width - 28.f, size.height - 24.f });

    auto* topMenu = CCMenu::create();
    if (!topMenu) return false;
    topMenu->setContentSize(size);
    topMenu->ignoreAnchorPointForPosition(false);
    topMenu->setAnchorPoint({ 0.f, 0.f });
    topMenu->setPosition({ 0.f, 0.f });
    topMenu->addChild(help);
    m_mainLayer->addChild(topMenu, 10);

    auto* hint = CCLabelTTF::create(
        "Checkmarks show selection; Heatmap is the true on/off toggle.",
        "Arial",
        10.f
    );
    if (hint) {
        hint->setColor({ 235, 220, 240 });
        hint->setPosition({ size.width / 2.f, 20.f });
        m_mainLayer->addChild(hint, 5);
    }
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
    EditorUtilsHelpPopup::create()->show();
}
