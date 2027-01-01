#pragma once
#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <vector>

class SmartAlignmentPopup final : public geode::Popup {
public:
    static SmartAlignmentPopup* create();
protected:
    bool init() override;
private:
    struct Entry {
        GameObject* object = nullptr;
        cocos2d::CCPoint original{};
        bool selected = false;
    };
    std::vector<Entry> m_entries;
    std::vector<std::pair<GameObject*, cocos2d::CCPoint>> m_undo;
    cocos2d::CCLayer* m_listLayer = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    cocos2d::CCMenu* m_rows = nullptr;
    void scan();
    void rebuildRows();
    void refreshStatus();
    void onToggleObject(cocos2d::CCObject*);
    void onSelectAll(cocos2d::CCObject*);
    void onClear(cocos2d::CCObject*);
    void onAlignLeft(cocos2d::CCObject*);
    void onAlignRight(cocos2d::CCObject*);
    void onAlignTop(cocos2d::CCObject*);
    void onAlignBottom(cocos2d::CCObject*);
    void onCenterX(cocos2d::CCObject*);
    void onCenterY(cocos2d::CCObject*);
    void onDistributeX(cocos2d::CCObject*);
    void onDistributeY(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);
    void align(int mode);
    void distribute(bool horizontal);
};
