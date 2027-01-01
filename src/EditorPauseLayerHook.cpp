#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>

#include "ui/EditorUtilsMenu.hpp"

using namespace geode::prelude;

class $modify(NoctalyEditorPauseLayer, EditorPauseLayer) {
    void customSetup() {
        EditorPauseLayer::customSetup();

        auto const winSize = CCDirector::sharedDirector()->getWinSize();

        auto* sideMenu = CCMenu::create();
        if (!sideMenu) {
            return;
        }

        auto* buttonSprite = ButtonSprite::create(
            "EU",
            42.f,
            true,
            "bigFont.fnt",
            "GJ_button_05.png",
            36.f,
            0.8f
        );

        auto* button = CCMenuItemSpriteExtra::create(
            buttonSprite,
            this,
            menu_selector(NoctalyEditorPauseLayer::onOpenEditorUtils)
        );
        button->setID("noctaly-editor-utils-button");

        sideMenu->addChild(button);
        sideMenu->setContentSize({ 54.f, 64.f });
        sideMenu->setLayout(
            AxisLayout::create(Axis::Column)
                ->setGap(6.f)
                ->setAutoScale(true)
                ->setAxisAlignment(AxisAlignment::Center)
                ->setCrossAxisAlignment(AxisAlignment::Center)
        );
        sideMenu->updateLayout();

        // A self-contained side menu avoids relying on undocumented pause-menu child IDs.
        sideMenu->setPosition({ winSize.width - 34.f, winSize.height * 0.5f });
        this->addChild(sideMenu, 1000);
    }

    void onOpenEditorUtils(CCObject*) {
        EditorUtilsMenu::create()->show();
    }
};
