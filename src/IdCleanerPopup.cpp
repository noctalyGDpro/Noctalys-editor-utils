#include "IdCleanerPopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/ui/Popup.hpp>

#include <Geode/binding/EffectGameObject.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <cocos-ext.h>

#include <algorithm>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

using namespace geode::prelude;

class IdCleanerPopup::MenuHandler final : public CCNode {
public:
    static MenuHandler* create(IdCleanerPopup* owner) {
        auto* ret = new MenuHandler();
        if (ret && ret->init()) {
            ret->m_owner = owner;
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void onClean(CCObject* sender) {
        if (m_owner) {
            m_owner->onCleanSelected(sender);
        }
    }

    void onUndoClick(CCObject* sender) {
        if (m_owner) {
            m_owner->onUndo(sender);
        }
    }

private:
    bool init() override {
        return CCNode::init();
    }

    IdCleanerPopup* m_owner = nullptr;
};

IdCleanerPopup* IdCleanerPopup::create() {
    auto* popup = new IdCleanerPopup();
    if (popup && popup->init()) {
        popup->autorelease();
        return popup;
    }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool IdCleanerPopup::init() {
    if (!geode::Popup::init(390.f, 285.f)) {
        return false;
    }

    this->setTitle("Dead-ID & Orphan Cleaner");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 390.f, 285.f, "Dead-ID & Orphan Cleaner", "Scans the whole level for unused group IDs and suspicious or broken trigger references. Read the report first. Clean Selected applies the safe cleanup candidates selected in this tool; it does not delete trigger objects. Undo reverses the last cleanup. Check the result before saving the level.")) return false;

    // Geode's Popup custom content belongs in m_mainLayer.
    // The separate handler is a CCNode/CCObject callback target.
    m_menuHandler = MenuHandler::create(this);
    if (!m_menuHandler) {
        return false;
    }
    m_mainLayer->addChild(m_menuHandler);

    auto* scrollContent = CCLayer::create();
    if (!scrollContent) {
        return false;
    }
    scrollContent->setContentSize({ 338.f, 150.f });

    auto* reportCard = CCLayerColor::create(ccc4(48, 31, 58, 220), 338.f, 150.f);
    if (!reportCard) return false;
    reportCard->setPosition({ 26.f, 78.f });
    m_mainLayer->addChild(reportCard, 0);

    m_reportLabel = CCLabelBMFont::create("SCANNING EDITOR OBJECTS...", "chatFont.fnt");
    if (!m_reportLabel) {
        return false;
    }
    m_reportLabel->setAnchorPoint({ 0.f, 1.f });
    m_reportLabel->setAlignment(kCCTextAlignmentLeft);
    m_reportLabel->setWidth(320.f);
    m_reportLabel->setScale(0.62f);
    m_reportLabel->setColor(ccc3(255, 255, 255));
    m_reportLabel->setPosition({ 9.f, 141.f });
    scrollContent->addChild(m_reportLabel);

    auto* scroll = extension::CCScrollView::create({ 342.f, 154.f }, scrollContent);
    if (!scroll) {
        return false;
    }
    scroll->setDirection(extension::kCCScrollViewDirectionVertical);
    scroll->setPosition({ 24.f, 76.f });
    m_mainLayer->addChild(scroll);

    auto* cleanSprite = ButtonSprite::create(
        "Clean Selected", 120.f, true, "bigFont.fnt",
        "GJ_button_01.png", 36.f, 0.65f
    );
    auto* undoSprite = ButtonSprite::create(
        "Undo", 75.f, true, "bigFont.fnt",
        "GJ_button_01.png", 36.f, 0.65f
    );
    if (!cleanSprite || !undoSprite) {
        return false;
    }

    auto* cleanButton = CCMenuItemSpriteExtra::create(
        cleanSprite,
        nullptr,
        m_menuHandler,
        menu_selector(IdCleanerPopup::MenuHandler::onClean)
    );
    if (!cleanButton) {
        return false;
    }
    cleanButton->setID("clean-selected-button");

    m_undoButton = CCMenuItemSpriteExtra::create(
        undoSprite,
        nullptr,
        m_menuHandler,
        menu_selector(IdCleanerPopup::MenuHandler::onUndoClick)
    );
    if (!m_undoButton) {
        return false;
    }
    m_undoButton->setID("undo-clean-button");
    m_undoButton->setEnabled(false);

    auto* actionMenu = CCMenu::create();
    if (!actionMenu) {
        return false;
    }
    actionMenu->addChild(cleanButton);
    actionMenu->addChild(m_undoButton);
    actionMenu->setContentSize({ 250.f, 42.f });
    actionMenu->setLayout(
        AxisLayout::create(Axis::Row)
            ->setGap(12.f)
            ->setAutoScale(true)
            ->setAxisAlignment(AxisAlignment::Center)
            ->setCrossAxisAlignment(AxisAlignment::Center)
    );
    actionMenu->updateLayout();
    actionMenu->setPosition({ 195.f, 42.f });
    m_mainLayer->addChild(actionMenu);

    scanLevel();
    refreshReportText();
    return true;
}

bool IdCleanerPopup::isValidGroupID(int id) noexcept {
    return id >= 1 && id <= 9999;
}

void IdCleanerPopup::scanLevel() {
    m_report = {};

    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) {
        return;
    }

    std::unordered_map<int, int> objectCounts;
    std::unordered_map<int, int> triggerTargets;
    std::unordered_set<GameObject*> visited;
    std::vector<EffectGameObject*> triggers;

    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object || !visited.insert(object).second) {
            continue;
        }

        ++m_report.scannedObjectCount;

        // TODO(VERIFY-BINDINGS): verify m_groupCount and getGroupID(index)
        // against the generated v6.2.1 GD 2.2091 bindings for both targets.
        int const groupCount = static_cast<int>(object->m_groupCount);
        for (int i = 0; i < groupCount; ++i) {
            int const groupID = object->getGroupID(i);
            if (isValidGroupID(groupID)) {
                ++objectCounts[groupID];
            }
        }

        if (auto* trigger = typeinfo_cast<EffectGameObject*>(object)) {
            ++m_report.scannedTriggerCount;
            triggers.push_back(trigger);

            // TODO(VERIFY-BINDINGS): verify these trigger fields against both
            // generated platform binding sets before enabling destructive cleanup.
            int const targetID = trigger->m_targetGroupID;
            int const centerID = trigger->m_centerGroupID;

            if (isValidGroupID(targetID)) {
                ++triggerTargets[targetID];
            }
            if (isValidGroupID(centerID)) {
                ++triggerTargets[centerID];
            }

            if (trigger->m_isSpawnTriggered && !isValidGroupID(targetID)) {
                ++m_report.brokenSpawnTriggerCount;
                if (targetID == 0) {
                    ++m_report.invalidSpawnTargetCount;
                }
            }
        }
    }

    for (auto const& [groupID, count] : objectCounts) {
        if (count > 0 && triggerTargets[groupID] == 0) {
            m_report.unusedGroupIDs.push_back(groupID);
        }
    }

    for (auto* trigger : triggers) {
        if (!trigger) {
            continue;
        }

        int const targetID = trigger->m_targetGroupID;
        int const centerID = trigger->m_centerGroupID;
        bool const orphanTarget =
            (isValidGroupID(targetID) && objectCounts[targetID] == 0) ||
            (isValidGroupID(centerID) && objectCounts[centerID] == 0);

        if (orphanTarget) {
            ++m_report.orphanTriggerCount;
        }
    }

    std::sort(m_report.unusedGroupIDs.begin(), m_report.unusedGroupIDs.end());
}

void IdCleanerPopup::refreshReportText() {
    if (!m_reportLabel) {
        return;
    }

    std::ostringstream out;
    out << "SCAN SUMMARY\n\n";
    out << "Objects checked: " << m_report.scannedObjectCount << "\n";
    out << "Triggers checked: " << m_report.scannedTriggerCount << "\n\n";
    out << "POTENTIAL ISSUES\n";
    out << "Unused group IDs: " << m_report.unusedGroupIDs.size() << "\n";
    out << "Orphan trigger targets: " << m_report.orphanTriggerCount << "\n";
    out << "Broken spawn triggers: " << m_report.brokenSpawnTriggerCount << "\n";
    out << "Spawn targets set to 0: " << m_report.invalidSpawnTargetCount << "\n\n";

    out << "UNUSED GROUP ID LIST: ";
    if (m_report.unusedGroupIDs.empty()) {
        out << "none";
    }
    else {
        for (size_t i = 0; i < m_report.unusedGroupIDs.size(); ++i) {
            if (i != 0) {
                out << ", ";
            }
            out << m_report.unusedGroupIDs[i];
        }
    }

    out << "\n\nSafe cleanup currently removes only unused group assignments.";
    out << "\nOrphan/broken trigger deletion is disabled pending removal-API verification.";

    m_reportLabel->setString(out.str().c_str());
}

void IdCleanerPopup::onCleanSelected(CCObject*) {
    if (m_report.unusedGroupIDs.empty()) {
        FLAlertLayer::create(
            "Nothing to clean",
            "No unused group assignments were found.",
            "OK"
        )->show();
        return;
    }

    // Modal confirmation; the owning popup remains alive behind the dialog.
    auto* self = this;

    std::ostringstream message;
    message << "Remove " << m_report.unusedGroupIDs.size()
            << " unused group ID assignment(s)?\n\n"
            << "An in-memory undo snapshot will be created first.\n"
            << "Orphan and broken trigger objects will not be deleted.";

    createQuickPopup(
        "Confirm cleanup",
        message.str(),
        "Cancel",
        "Clean",
        [self](FLAlertLayer*, bool confirmed) {
            if (confirmed && self) {
                self->applySafeCleanup();
            }
        }
    );
}

void IdCleanerPopup::applySafeCleanup() {
    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) {
        FLAlertLayer::create(
            "Cleanup failed",
            "The editor is no longer available.",
            "OK"
        )->show();
        return;
    }

    // Snapshot every assignment before changing the first object.
    m_lastUndo.clear();
    std::unordered_set<int> unused(
        m_report.unusedGroupIDs.begin(),
        m_report.unusedGroupIDs.end()
    );

    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object) {
            continue;
        }

        // TODO(VERIFY-BINDINGS): verify m_groupCount and getGroupID(index).
        int const groupCount = static_cast<int>(object->m_groupCount);
        for (int i = 0; i < groupCount; ++i) {
            int const groupID = object->getGroupID(i);
            if (unused.contains(groupID)) {
                m_lastUndo.push_back({ object, groupID });
            }
        }
    }

    m_hasUndo = !m_lastUndo.empty();
    if (m_undoButton) {
        m_undoButton->setEnabled(m_hasUndo);
    }

    // Only remove group assignments. Trigger deletion is intentionally disabled.
    for (auto const& entry : m_lastUndo) {
        if (entry.object) {
            entry.object->removeFromGroup(entry.groupID);
        }
    }

    scanLevel();
    refreshReportText();

    FLAlertLayer::create(
        "Cleanup complete",
        "Unused group assignments were removed. Use Undo to restore them.",
        "OK"
    )->show();
}

bool IdCleanerPopup::restoreLastCleanup() {
    if (!m_hasUndo || m_lastUndo.empty()) {
        return false;
    }

    for (auto const& entry : m_lastUndo) {
        if (entry.object && isValidGroupID(entry.groupID)) {
            entry.object->addToGroup(entry.groupID);
        }
    }

    m_lastUndo.clear();
    m_hasUndo = false;
    if (m_undoButton) {
        m_undoButton->setEnabled(false);
    }

    scanLevel();
    refreshReportText();
    return true;
}

void IdCleanerPopup::onUndo(CCObject*) {
    if (!restoreLastCleanup()) {
        FLAlertLayer::create(
            "Nothing to undo",
            "There is no cleanup operation to undo.",
            "OK"
        )->show();
        return;
    }

    FLAlertLayer::create(
        "Undo complete",
        "The removed group assignments were restored.",
        "OK"
    )->show();
}
