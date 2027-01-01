#pragma once
#include <Geode/Geode.hpp>
#include <vector>

class ObjectSearchReplacePopup final : public geode::Popup {
public:
    static ObjectSearchReplacePopup* create();
protected:
    bool init() override;
private:
    struct Match { GameObject* object = nullptr; int oldID = 0; };
    std::vector<Match> m_matches;
    std::vector<Match> m_undo;
    int m_searchID = 1;
    int m_replaceID = 1;
    bool m_previewed = false;
    cocos2d::CCLabelBMFont* m_report = nullptr;
    void refresh();
    void scan();
    void onSearchDown(cocos2d::CCObject*);
    void onSearchUp(cocos2d::CCObject*);
    void onReplaceDown(cocos2d::CCObject*);
    void onReplaceUp(cocos2d::CCObject*);
    void onPreview(cocos2d::CCObject*);
    void onApply(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);
};
