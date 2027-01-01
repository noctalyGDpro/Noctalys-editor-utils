#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <utility>

class BatchScalePopup final : public geode::Popup {
public:
    static BatchScalePopup* create();
protected:
    bool init() override;
private:
    int m_objectID = 1;
    float m_factor = 1.25f;
    bool m_previewReady = false;
    std::vector<GameObject*> m_targets;
    struct ScaleState { GameObject* object; float x; float y; };
    std::vector<ScaleState> m_undo;
    cocos2d::CCLabelBMFont* m_info = nullptr;
    void refresh();
    void scan();
    void onIDDown(cocos2d::CCObject*);
    void onIDUp(cocos2d::CCObject*);
    void onCycleFactor(cocos2d::CCObject*);
    void onPreview(cocos2d::CCObject*);
    void onApply(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);
};
