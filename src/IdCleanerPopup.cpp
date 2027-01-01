#include "IdCleanerPopup.hpp"

#include <Geode/binding/EffectGameObject.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <cocos-ext.h>

#include <algorithm>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

using namespace geode::prelude;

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
    if (!Popup::init(390.f, 285.f)) {
        return false;
    }

    this->setTitle("Dead-ID & Orphan Cleaner");

    auto* scrollContent = CCLayer::create();
    scrollContent->setContentSize({ 338.f, 150.f });

    m_reportLabel = CCLabelBMFont::create("Scanning editor objects...", "chatFont.fnt");
    m_reportLabel->setAnchorPoint({ 0.f, 1.f });
    m_reportLabel->setAlignment(kCCTextAlignmentLeft);
    m_reportLabel->setWidth(326.f);
    m_reportLabel->setScale(0.55f);
    m_reportLabel->setPosition({ 6.f, 144.f });
    scrollContent->addChild(m_reportLabel);

    auto* scroll = extension::CCScrollView::create({ 342.f, 154.f }, scrollContent);
    if (!scroll) {
        return false;
    }
    scroll->setDirection(extension::kCCScrollViewDirectionVertical);
    scroll->setPosition({ 24.f, 76.f });
    this->addChild(scroll);

    auto* actionMenu = CCMenu::create();
    auto* cleanButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Clean Selected", 120.f, true, "bigFont.fnt", "GJ_button_01.png", 36.f, 0.65f),
        this,
        menu_selector(IdCleanerPopup::onCleanSelected)
    );
    cleanButton->setID("clean-selected-button");

    m_undoButton = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Undo", 75.f, true, "bigFont.fnt", "GJ_button_05.png", 36.f, 0.65f),
        this,
        menu_selector(IdCleanerPopup::onUndo)
    );
    m_undoButton->setID("undo-clean-button");
    m_undoButton->setEnabled(false);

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
    this->addChild(actionMenu);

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

    // CCArrayExt provides typed iteration and avoids raw index casts.
    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object || !visited.insert(object).second) {
            continue;
        }

        ++m_report.scannedObjectCount;

        // TODO(VERIFY-BINDINGS): confirm GameObject::m_groupCount visibility/type
        // in the exact Geode v6.2.1 bindings package for BOTH win and android.
        // The 2.2091 game layout exposes m_groupCount and GameObject::getGroupID(index).
        auto const groupCount = static_cast<int>(object->m_groupCount);
        for (int i = 0; i < groupCount; ++i) {
            int const groupID = object->getGroupID(i);
            if (isValidGroupID(groupID)) {
                ++objectCounts[groupID];
            }
        }

        if (auto* trigger = typeinfo_cast<EffectGameObject*>(object)) {
            ++m_report.scannedTriggerCount;

            // These fields are present in the 2.2091 EffectGameObject layout.
            triggers.push_back(trigger);

            int const targetID = trigger->m_targetGroupID;
            int const centerID = trigger->m_centerGroupID;
            if (isValidGroupID(targetID)) {
                ++triggerTargets[targetID];
            }
            if (isValidGroupID(centerID)) {
                ++triggerTargets[centerID];
            }

            if (trigger->m_isSpawnTriggered) {
                if (!isValidGroupID(targetID)) {
                    ++m_report.brokenSpawnTriggerCount;
                    if (targetID == 0) {
                        ++m_report.invalidSpawnTargetCount;
                    }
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
    out << "Scan results\n\n";
    out << "Objects scanned: " << m_report.scannedObjectCount << "\n";
    out << "Triggers scanned: " << m_report.scannedTriggerCount << "\n\n";
    out << "Unused group IDs: " << m_report.unusedGroupIDs.size() << "\n";
    out << "Orphan trigger targets: " << m_report.orphanTriggerCount << "\n";
    out << "Broken spawn triggers: " << m_report.brokenSpawnTriggerCount << "\n";
    out << "Spawn targets equal to 0: " << m_report.invalidSpawnTargetCount << "\n\n";

    out << "Unused IDs: ";
    if (m_report.unusedGroupIDs.empty()) {
        out << "none";
    } else {
        for (size_t i = 0; i < m_report.unusedGroupIDs.size(); ++i) {
            if (i != 0) out << ", ";
            out << m_report.unusedGroupIDs[i];
        }
    }

    out << "\n\nSafe cleanup currently removes only unused group assignments.";
    out << "\nOrphan/broken trigger deletion is withheld until the exact";
    out << "\nLevelEditorLayer removal API is verified for both platforms.";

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

    // The confirmation dialog is modal and this popup remains behind it.
    // Avoid constructing geode::Ref from a raw pointer (unsupported by Geode v6).
    auto* self = this;

    std::ostringstream message;
    message << "Remove " << m_report.unusedGroupIDs.size()
            << " unused group ID assignment(s)?\n\n"
            << "An in-memory undo snapshot will be created first.\n"
            << "Orphan and broken trigger objects will not be deleted in this build.";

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
        FLAlertLayer::create("Cleanup failed", "The editor is no longer available.", "OK")->show();
        return;
    }

    // Build the complete undo snapshot before the first mutation.
    m_lastUndo.clear();
    std::unordered_set<int> unused(
        m_report.unusedGroupIDs.begin(),
        m_report.unusedGroupIDs.end()
    );

    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object) {
            continue;
        }

        // TODO(VERIFY-BINDINGS): confirm m_groupCount type/visibility in v6.2.1
        // headers for both targets. getGroupID(index) is used instead of
        // accessing the backing m_groups storage directly.
        int const groupCount = static_cast<int>(object->m_groupCount);
        for (int i = 0; i < groupCount; ++i) {
            int const groupID = object->getGroupID(i);
            if (unused.contains(groupID)) {
                m_lastUndo.push_back({ object, groupID });
            }
        }
    }

    m_hasUndo = true;
    if (m_undoButton) {
        m_undoButton->setEnabled(true);
    }

    // Apply only the operation with a verified public GameObject API.
    for (auto const& entry : m_lastUndo) {
        if (entry.object) {
            entry.object->removeFromGroup(entry.groupID);
        }
    }

    scanLevel();
    refreshReportText();

    FLAlertLayer::create(
        "Cleanup complete",
        "Unused group assignments were removed. The previous assignments are available through Undo.",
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
        FLAlertLayer::create("Nothing to undo", "There is no cleanup operation to undo.", "OK")->show();
        return;
    }

    FLAlertLayer::create("Undo complete", "The removed group assignments were restored.", "OK")->show();
}
