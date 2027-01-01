#pragma once
#include <Geode/Geode.hpp>

class SyncCalibratorPopup final : public geode::Popup {
public:
    static SyncCalibratorPopup* create();
protected:
    bool init() override;
private:
    int m_offsetMs = 0;
    int m_savedOffsetMs = 0;
    int m_checkpoint = 1;
    cocos2d::CCLabelBMFont* m_summary = nullptr;
    void refreshSummary();
    void onNudgeSmallBack(cocos2d::CCObject*);
    void onNudgeSmallForward(cocos2d::CCObject*);
    void onNudgeLargeBack(cocos2d::CCObject*);
    void onNudgeLargeForward(cocos2d::CCObject*);
    void onSave(cocos2d::CCObject*);
    void onRestore(cocos2d::CCObject*);
    void onReset(cocos2d::CCObject*);
    void onNextCheckpoint(cocos2d::CCObject*);
};
