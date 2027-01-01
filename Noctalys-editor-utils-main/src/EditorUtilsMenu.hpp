#pragma once
#include <Geode/Geode.hpp>

class EditorUtilsMenu final : public geode::Popup {
public:
    static EditorUtilsMenu* create();
protected:
    bool init() override;
private:
    void onIdCleaner(cocos2d::CCObject* sender);
    void onToggleHeatmap(cocos2d::CCObject* sender);
    void onOptimizer(cocos2d::CCObject* sender);
    void onBeatMarkers(cocos2d::CCObject* sender);
    void onSyncCalibrator(cocos2d::CCObject* sender);
    void onSmartAlignment(cocos2d::CCObject* sender);
    void onSmartGrouping(cocos2d::CCObject* sender);
    void onObjectSearchReplace(cocos2d::CCObject* sender);
    void onBatchTransform(cocos2d::CCObject* sender);
    void onLevelAudit(cocos2d::CCObject* sender);
    void onBatchRotate(cocos2d::CCObject* sender);
    void onBatchScale(cocos2d::CCObject* sender);
    void onObjectMirror(cocos2d::CCObject* sender);
    void onHelp(cocos2d::CCObject* sender);
};
