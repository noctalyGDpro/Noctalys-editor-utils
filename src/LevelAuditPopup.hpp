#pragma once
#include <Geode/Geode.hpp>
class LevelAuditPopup final : public geode::Popup {
public: static LevelAuditPopup* create();
protected: bool init() override;
private:
 cocos2d::CCLabelBMFont* m_report=nullptr;
 void scan(); void onRescan(cocos2d::CCObject*);
};
