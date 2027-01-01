#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <utility>

class ObjectMirrorPopup final : public geode::Popup {
public:
    static ObjectMirrorPopup* create();
protected:
    bool init() override;
private:
    int m_objectID = 1;
    bool m_horizontal = true;
    bool m_previewReady = false;
    std::vector<GameObject*> m_targets;
    std::vector<std::pair<GameObject*, cocos2d::CCPoint>> m_undo;
    cocos2d::CCLabelBMFont* m_info = nullptr;
    void refresh();
    void scan();
    void onIDDown(cocos2d::CCObject*);
    void onIDUp(cocos2d::CCObject*);
    void onToggleAxis(cocos2d::CCObject*);
    void onPreview(cocos2d::CCObject*);
    void onApply(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);
};
