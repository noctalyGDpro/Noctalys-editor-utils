#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>

class SmartGroupingPopup final : public geode::Popup {
public:
    static SmartGroupingPopup* create();
protected:
    bool init() override;
public:
    struct Group {
        std::string name;
        std::vector<GameObject*> objects;
    };
private:
    std::vector<Group> m_groups;
    std::vector<GameObject*> m_editorObjects;
    std::vector<bool> m_selected;
    int m_activeGroup = -1;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    cocos2d::CCLayer* m_listLayer = nullptr;
    cocos2d::CCMenu* m_rows = nullptr;
    void scan();
    void rebuild();
    void updateStatus();
    void onToggle(cocos2d::CCObject*);
    void onMakeGroup(cocos2d::CCObject*);
    void onSelectGroup(cocos2d::CCObject*);
    void onUngroup(cocos2d::CCObject*);
    void onMoveLeft(cocos2d::CCObject*);
    void onMoveRight(cocos2d::CCObject*);
    void onMoveUp(cocos2d::CCObject*);
    void onMoveDown(cocos2d::CCObject*);
};
