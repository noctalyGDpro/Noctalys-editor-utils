#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/binding/GameObject.hpp>

#include <vector>

class OptimizerPopup final : public geode::Popup {
public:
    static OptimizerPopup* create();

protected:
    bool init() override;

private:
    struct DuplicateCandidate {
        int objectID = 0;
        cocos2d::CCPoint position{};
        std::vector<GameObject*> objects;
        bool selected = false;
    };

    struct DetailBackup {
        GameObject* object = nullptr;
        bool wasHighDetail = false;
    };

    std::vector<DuplicateCandidate> m_candidates;
    std::vector<DetailBackup> m_undoState;

    cocos2d::CCLabelBMFont* m_reportLabel = nullptr;
    cocos2d::CCLayer* m_scrollContent = nullptr;
    cocos2d::CCMenu* m_candidateMenu = nullptr;
    bool m_showDetailPreview = false;
    bool m_hasUndo = false;

    unsigned m_totalObjects = 0;
    unsigned m_highDetailObjects = 0;
    unsigned m_lowDetailObjects = 0;
    unsigned m_duplicateExtraObjects = 0;

    void scanLevel();
    void refreshReport();
    void rebuildCandidateList();
    void onRescan(cocos2d::CCObject* sender);
    void onToggleCandidate(cocos2d::CCObject* sender);
    void onSelectAll(cocos2d::CCObject* sender);
    void onClearSelection(cocos2d::CCObject* sender);
    void onToggleDetailPreview(cocos2d::CCObject* sender);
    void onMarkSelectedHighDetail(cocos2d::CCObject* sender);
    void onUndo(cocos2d::CCObject* sender);

    void applySelectedHighDetail();
    bool restoreDetailBackup();
};
