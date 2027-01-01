#pragma once

#include <Geode/Geode.hpp>

class EditorUtilsMenu final : public geode::Popup {
public:
    static EditorUtilsMenu* create();

protected:
    bool init();

private:
    void onIdCleaner(cocos2d::CCObject* sender);\n    void onToggleHeatmap(cocos2d::CCObject* sender);
};
