#include "EditorUtilsMenu.hpp"
#include "IdCleanerPopup.hpp"
#include "HeatmapOverlay.hpp"
#include "OptimizerPopup.hpp"
#include "BeatMarkerTool.hpp"

using namespace geode::prelude;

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
    if (!Popup::init(280.f, 235.f)) {
        return false;
    }

    this->setTitle("Editor Utils");

    auto* menu = CCMenu::create();
    if (!menu) {
        return false;
    }

    auto* cleanerButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Dead-ID Cleaner", 150.f, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.7f),
        this,
        menu_selector(EditorUtilsMenu::onIdCleaner)
    );
    cleanerButton->setID("id-cleaner-button");

    auto* heatmapButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Toggle Heatmap", 150.f, true, "bigFont.fnt", "GJ_button_05.png", 30.f, 0.7f),
        this,
        menu_selector(EditorUtilsMenu::onToggleHeatmap)
    );
    auto* optimizerButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Smart Optimizer", 150.f, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.7f),
        this,
        menu_selector(EditorUtilsMenu::onOptimizer)
    );
    auto* beatButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Beat Markers", 150.f, true, "bigFont.fnt", "GJ_button_05.png", 30.f, 0.7f),
        this,
        menu_selector(EditorUtilsMenu::onBeatMarkers)
    );
    if (!heatmapButton || !optimizerButton || !beatButton) {
        return false;
    }
    heatmapButton->setID("heatmap-toggle-button");
    optimizerButton->setID("optimizer-button");
    beatButton->setID("beat-marker-button");

    menu->addChild(cleanerButton);
    menu->addChild(heatmapButton);
    menu->addChild(optimizerButton);
    menu->addChild(beatButton);
    menu->setContentSize({ 190.f, 180.f });
    menu->setLayout(
        AxisLayout::create(Axis::Column)
            ->setGap(8.f)
            ->setAutoScale(true)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
    );
    menu->updateLayout();
    menu->setPosition({ 140.f, 112.f });
    this->addChild(menu);

    return true;
}

void EditorUtilsMenu::onIdCleaner(CCObject*) {
    IdCleanerPopup::create()->show();
}

void EditorUtilsMenu::onToggleHeatmap(CCObject*) {
    bool const enabled = HeatmapOverlay::toggleForCurrentEditor();
    FLAlertLayer::create(
        "Editor Heatmap",
        enabled ? "Heatmap overlay enabled." : "Heatmap overlay disabled.",
        "OK"
    )->show();
}

void EditorUtilsMenu::onOptimizer(CCObject*) {
    OptimizerPopup::create()->show();
}

void EditorUtilsMenu::onBeatMarkers(CCObject*) {
    BeatMarkerTool::create()->show();
}
