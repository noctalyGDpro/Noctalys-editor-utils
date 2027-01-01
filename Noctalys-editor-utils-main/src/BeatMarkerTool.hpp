#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

class BeatMarkerOverlay;

class BeatMarkerTool final : public geode::Popup {
public:
    static BeatMarkerTool* create();

protected:
    bool init() override;

private:
    float m_bpm = 120.f;
    int m_offsetMs = 0;
    int m_transientIntervalMs = 500;
    float m_editorUnitsPerSecond = 300.f;

    cocos2d::CCLabelBMFont* m_summary = nullptr;

    void refreshSummary();
    void onBpmDown(cocos2d::CCObject* sender);
    void onBpmUp(cocos2d::CCObject* sender);
    void onOffsetDown(cocos2d::CCObject* sender);
    void onOffsetUp(cocos2d::CCObject* sender);
    void onTransientDown(cocos2d::CCObject* sender);
    void onTransientUp(cocos2d::CCObject* sender);
    void onGenerate(cocos2d::CCObject* sender);
    void onClear(cocos2d::CCObject* sender);
};
