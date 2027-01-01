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

        auto* icon = CCSprite::create("noctaly-editor-utils-icon.png");
        if (!icon) {
            icon = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        if (!icon) return;
        icon->setScale(0.052f);
        auto* button = CCMenuItemSpriteExtra::create(
            icon, this, menu_selector(NoctalyEditorPauseLayer::onOpenEditorUtils)
        );
        if (!button) return;
        button->setID("noctaly-editor-utils-button");
        sideMenu->addChild(button);
        sideMenu->setContentSize({58.f, 64.f});
        sideMenu->setPosition({winSize.width - 34.f, winSize.height * 0.5f});
        this->addChild(sideMenu, 1000);
    }
    void onOpenEditorUtils(CCObject*) { EditorUtilsMenu::create()->show(); }
};
