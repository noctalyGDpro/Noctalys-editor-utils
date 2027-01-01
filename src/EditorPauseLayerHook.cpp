#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include "EditorUtilsMenu.hpp"

using namespace geode::prelude;

class $modify(NoctalyEditorPauseLayer, EditorPauseLayer) {
    void customSetup() {
        EditorPauseLayer::customSetup();

        auto const winSize = CCDirector::sharedDirector()->getWinSize();
        auto* sideMenu = CCMenu::create();
        if (!sideMenu) return;

        // Load the mod's own pink gear logo instead of displaying the text "EU".
        auto* icon = CCSprite::create("noctaly-editor-utils-icon.png"_spr);
        if (!icon) {
            icon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        if (!icon) return;

        icon->setScale(0.12f);
        auto* button = CCMenuItemSpriteExtra::create(
            icon,
            this,
            menu_selector(NoctalyEditorPauseLayer::onOpenEditorUtils)
        );
        if (!button) return;
        button->setID("noctaly-editor-utils-button");

        sideMenu->addChild(button);
        sideMenu->setContentSize({84.f, 84.f});
        sideMenu->ignoreAnchorPointForPosition(false);
        sideMenu->setAnchorPoint({0.f, 0.f});
        button->setPosition({42.f, 42.f});
        sideMenu->setPosition({winSize.width - 84.f, 0.f});
        this->addChild(sideMenu, 1000);
    }

    void onOpenEditorUtils(CCObject*) {
        EditorUtilsMenu::create()->show();
    }
};
