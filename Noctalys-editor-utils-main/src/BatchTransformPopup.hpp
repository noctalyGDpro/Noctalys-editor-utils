#pragma once
#include <Geode/Geode.hpp>
#include <vector>
class BatchTransformPopup final : public geode::Popup {
public: static BatchTransformPopup* create();
protected: bool init() override;
private:
    int m_objectID=1; float m_step=1.f; bool m_preview=false;
    std::vector<std::pair<GameObject*, cocos2d::CCPoint>> m_undo;
    cocos2d::CCLabelBMFont* m_info=nullptr;
    void refresh(); void move(float x,float y);
    void onIDDown(cocos2d::CCObject*); void onIDUp(cocos2d::CCObject*);
    void onStep(cocos2d::CCObject*); void onPreview(cocos2d::CCObject*);
    void onLeft(cocos2d::CCObject*); void onRight(cocos2d::CCObject*);
    void onUp(cocos2d::CCObject*); void onDown(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);
};
