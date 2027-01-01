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

        // Three times the previous 0.12 scale, with a larger hit area.
        auto* icon = CCSprite::create("noctaly-editor-utils-icon.png"_spr);
        if (!icon) {
            icon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        if (!icon) return;

        icon->setScale(0.36f);
        auto* button = CCMenuItemSpriteExtra::create(
            icon,
            this,
            menu_selector(NoctalyEditorPauseLayer::onOpenEditorUtils)
        );
        if (!button) return;
        button->setID("noctaly-editor-utils-button");

        constexpr float menuSize = 252.f;
        sideMenu->addChild(button);
        sideMenu->setContentSize({ menuSize, menuSize });
        sideMenu->ignoreAnchorPointForPosition(false);
        sideMenu->setAnchorPoint({ 0.f, 0.f });
        button->setPosition({ menuSize / 2.f, menuSize / 2.f });
        sideMenu->setPosition({ winSize.width - menuSize, 0.f });
        this->addChild(sideMenu, 1000);
    }

    void onOpenEditorUtils(CCObject*) {
        EditorUtilsMenu::create()->show();
    }
};
