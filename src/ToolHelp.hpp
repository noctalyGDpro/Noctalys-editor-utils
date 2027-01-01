#pragma once

#include <Geode/Geode.hpp>
#include <string>

namespace noctaly::ui {

using namespace geode::prelude;

class ToolHelpHandler final : public cocos2d::CCNode {
public:
    static ToolHelpHandler* create(char const* title, char const* message) {
        auto* ret = new ToolHelpHandler();
        if (ret && ret->init()) {
            ret->m_title = title ? title : "Tool Help";
            ret->m_message = message ? message : "No help text is available.";
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void onHelp(cocos2d::CCObject*) {
        FLAlertLayer::create(m_title.c_str(), m_message.c_str(), "Got it")->show();
    }

private:
    std::string m_title;
    std::string m_message;
};

inline CCMenuItemSpriteExtra* makeToolHelpButton(
    cocos2d::CCNode* owner,
    char const* title,
    char const* message
) {
    if (!owner) return nullptr;

    auto* handler = ToolHelpHandler::create(title, message);
    auto* sprite = ButtonSprite::create(
        "?", 24.f, true, "bigFont.fnt", "GJ_button_05.png", 20.f, 0.56f
    );
    if (!handler || !sprite) return nullptr;

    owner->addChild(handler, 90);
    auto* button = CCMenuItemSpriteExtra::create(
        sprite, nullptr, handler, menu_selector(ToolHelpHandler::onHelp)
    );
    if (button) button->setID("noctaly-tool-help-button");
    return button;
}

inline bool addToolHelpButton(
    cocos2d::CCNode* mainLayer,
    float popupWidth,
    float popupHeight,
    char const* title,
    char const* message
) {
    if (!mainLayer) return false;
    auto* button = makeToolHelpButton(mainLayer, title, message);
    auto* menu = cocos2d::CCMenu::create();
    if (!button || !menu) return false;

    menu->setPosition({ 0.f, 0.f });
    button->setPosition({ popupWidth - 25.f, popupHeight - 43.f });
    menu->addChild(button);
    mainLayer->addChild(menu, 100);
    return true;
}

} // namespace noctaly::ui
