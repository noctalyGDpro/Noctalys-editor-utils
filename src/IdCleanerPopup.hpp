#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/binding/GameObject.hpp>
#include <vector>

class IdCleanerPopup final : public geode::Popup {
public:
    static IdCleanerPopup* create();

protected:
    bool init();

private:
    class MenuHandler;
    MenuHandler* m_menuHandler = nullptr;

    struct GroupRemoval {
        GameObject* object = nullptr;
        int groupID = 0;
    };

    struct ScanReport {
        std::vector<int> unusedGroupIDs;
        int orphanTriggerCount = 0;
        int brokenSpawnTriggerCount = 0;
        int invalidSpawnTargetCount = 0;
        int scannedObjectCount = 0;
        int scannedTriggerCount = 0;
    };

    ScanReport m_report;
    std::vector<GroupRemoval> m_lastUndo;
    cocos2d::CCLabelBMFont* m_reportLabel = nullptr;
    CCMenuItemSpriteExtra* m_undoButton = nullptr;
    bool m_hasUndo = false;

    void scanLevel();
    void refreshReportText();
    void onCleanSelected(cocos2d::CCObject* sender);
    void onUndo(cocos2d::CCObject* sender);
    void applySafeCleanup();
    bool restoreLastCleanup();

    static bool isValidGroupID(int id) noexcept;
};
