#include "EditorUtilsMenu.hpp"
#include "modules/IdCleanerPopup.hpp"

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
    if (!Popup::init(260.f, 190.f)) {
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

    menu->addChild(cleanerButton);
    menu->setContentSize({ 190.f, 50.f });
    menu->setLayout(
        AxisLayout::create(Axis::Column)
            ->setGap(8.f)
            ->setAutoScale(true)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
    );
    menu->updateLayout();
    menu->setPosition({ 130.f, 82.f });
    this->addChild(menu);

    return true;
}

void EditorUtilsMenu::onIdCleaner(CCObject*) {
    IdCleanerPopup::create()->show();
}
