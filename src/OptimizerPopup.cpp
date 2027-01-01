#include "OptimizerPopup.hpp"
#include "ToolHelp.hpp"

#include <Geode/binding/LevelEditorLayer.hpp>

#include <cocos-ext.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <sstream>
#include <tuple>
#include <utility>

using namespace geode::prelude;

namespace {
    using DuplicateKey = std::tuple<
        int,
        bool,
        std::int64_t, std::int64_t,
        std::int64_t,
        std::int64_t, std::int64_t,
        std::int64_t, std::int64_t
    >;

    std::int64_t quantize(float value) {
        return static_cast<std::int64_t>(
            std::llround(static_cast<double>(value) * 100.0)
        );
    }

    DuplicateKey makeDuplicateKey(GameObject* object) {
        auto const position = object->getPosition();
        auto const size = object->getContentSize();

        // TODO(VERIFY-BINDINGS): confirm GameObject::m_objectID and
        // GameObject::m_isHighDetail are exposed with these names by the
        // generated Geode v6.2.1 bindings for GD 2.2091 on both targets.
        return {
            object->m_objectID,
            object->m_isHighDetail,
            quantize(position.x),
            quantize(position.y),
            quantize(object->getRotation()),
            quantize(object->getScaleX()),
            quantize(object->getScaleY()),
            quantize(size.width),
            quantize(size.height)
        };
    }

    CCMenuItemSpriteExtra* makeOptimizerButton(
        char const* text,
        cocos2d::CCObject* target,
        cocos2d::SEL_MenuHandler callback,
        char const* frame,
        float width = 105.f
    ) {
        auto* sprite = ButtonSprite::create(
            text, width, true, "bigFont.fnt", frame, 30.f, 0.65f
        );
        if (!sprite) {
            return nullptr;
        }
        return CCMenuItemSpriteExtra::create(sprite, target, callback);
    }
}

OptimizerPopup* OptimizerPopup::create() {
    auto* popup = new OptimizerPopup();
    if (popup && popup->init()) {
        popup->autorelease();
        return popup;
    }

    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool OptimizerPopup::init() {
    if (!geode::Popup::init(410.f, 285.f)) {
        return false;
    }

    this->setTitle("Smart Batch / Detail Optimizer");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 410.f, 285.f, "Smart Batch / Detail Optimizer", "Rescan checks the level for possible duplicate objects with matching IDs and transforms. These are suggestions, not proof: overlapping objects may be intentional. Review the candidate groups, select the extra copies, then Apply to mark them High Detail. Undo restores their previous High Detail flags. No objects are deleted.")) return false;

    scanLevel();

    auto* menu = CCMenu::create();
    if (!menu) {
        return false;
    }
    menu->setPosition({ 0.f, 0.f });

    auto* rescan = makeOptimizerButton(
        "Rescan", this, menu_selector(OptimizerPopup::onRescan), "GJ_button_01.png"
    );
    auto* selectAll = makeOptimizerButton(
        "Select All", this, menu_selector(OptimizerPopup::onSelectAll), "GJ_button_01.png"
    );
    auto* clear = makeOptimizerButton(
        "Clear", this, menu_selector(OptimizerPopup::onClearSelection), "GJ_button_01.png"
    );
    auto* preview = makeOptimizerButton(
        "Detail Preview", this, menu_selector(OptimizerPopup::onToggleDetailPreview), "GJ_button_01.png"
    );
    auto* apply = makeOptimizerButton(
        "Mark Selected HD", this, menu_selector(OptimizerPopup::onMarkSelectedHighDetail), "GJ_button_01.png"
    );
    auto* undo = makeOptimizerButton(
        "Undo", this, menu_selector(OptimizerPopup::onUndo), "GJ_button_01.png"
    );

    if (!rescan || !selectAll || !clear || !preview || !apply || !undo) {
        return false;
    }

    rescan->setID("optimizer-rescan");
    selectAll->setID("optimizer-select-all");
    clear->setID("optimizer-clear-selection");
    preview->setID("optimizer-detail-preview");
    apply->setID("optimizer-mark-high-detail");
    undo->setID("optimizer-undo");

    rescan->setPosition({ 75.f, 68.f });
    selectAll->setPosition({ 205.f, 68.f });
    clear->setPosition({ 335.f, 68.f });
    preview->setPosition({ 75.f, 31.f });
    apply->setPosition({ 205.f, 31.f });
    undo->setPosition({ 335.f, 31.f });

    menu->addChild(rescan);
    menu->addChild(selectAll);
    menu->addChild(clear);
    menu->addChild(preview);
    menu->addChild(apply);
    menu->addChild(undo);
    m_mainLayer->addChild(menu);

    // The scrollable section holds the scan report and individual candidate rows.
    m_scrollContent = CCLayer::create();
    if (!m_scrollContent) {
        return false;
    }

    auto* scroll = extension::CCScrollView::create(
        { 366.f, 160.f },
        m_scrollContent
    );
    if (!scroll) {
        return false;
    }
    scroll->setDirection(extension::kCCScrollViewDirectionVertical);
    scroll->setPosition({ 22.f, 91.f });
    m_mainLayer->addChild(scroll);

    rebuildCandidateList();
    refreshReport();
    return true;
}

void OptimizerPopup::scanLevel() {
    m_candidates.clear();
    m_totalObjects = 0;
    m_highDetailObjects = 0;
    m_lowDetailObjects = 0;
    m_duplicateExtraObjects = 0;

    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) {
        return;
    }

    std::map<DuplicateKey, std::vector<GameObject*>> byTransform;

    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object) {
            continue;
        }

        ++m_totalObjects;

        // TODO(VERIFY-BINDINGS): see the matching field verification note
        // in makeDuplicateKey() before changing this flag in future revisions.
        if (object->m_isHighDetail) {
            ++m_highDetailObjects;
        }
        else {
            ++m_lowDetailObjects;
        }

        byTransform[makeDuplicateKey(object)].push_back(object);
    }

    for (auto& [key, objects] : byTransform) {
        if (objects.size() < 2) {
            continue;
        }

        DuplicateCandidate candidate;
        candidate.objectID = std::get<0>(key);
        if (!objects.empty() && objects.front()) {
            candidate.position = objects.front()->getPosition();
        }
        candidate.objects = std::move(objects);
        m_duplicateExtraObjects += static_cast<unsigned>(candidate.objects.size() - 1);
        m_candidates.push_back(std::move(candidate));
    }

    std::sort(
        m_candidates.begin(),
        m_candidates.end(),
        [](DuplicateCandidate const& lhs, DuplicateCandidate const& rhs) {
            if (lhs.position.x != rhs.position.x) {
                return lhs.position.x < rhs.position.x;
            }
            if (lhs.position.y != rhs.position.y) {
                return lhs.position.y < rhs.position.y;
            }
            return lhs.objectID < rhs.objectID;
        }
    );
}

void OptimizerPopup::refreshReport() {
    if (!m_reportLabel) {
        return;
    }

    unsigned selectedGroups = 0;
    unsigned selectedExtras = 0;

    for (auto const& candidate : m_candidates) {
        if (candidate.selected) {
            ++selectedGroups;
            if (candidate.objects.size() > 1) {
                selectedExtras += static_cast<unsigned>(candidate.objects.size() - 1);
            }
        }
    }

    std::ostringstream out;
    out << "OPTIMIZER SCAN\n\n";
    out << "Objects scanned: " << m_totalObjects << "\n";
    out << "Potential duplicate groups: " << m_candidates.size() << "\n";
    out << "Additional overlapping copies: " << m_duplicateExtraObjects << "\n\n";
    out << "HIGH DETAIL / LOW DETAIL\n";
    out << "High Detail objects: " << m_highDetailObjects << "\n";
    out << "Normal Detail objects: " << m_lowDetailObjects << "\n";
    out << "LDM-visible object estimate: " << m_lowDetailObjects << "\n";
    out << "HD-visible object estimate: " << m_totalObjects << "\n\n";
    out << "Selected duplicate groups: " << selectedGroups << "\n";
    out << "Selected extra copies: " << selectedExtras << "\n";

    if (m_showDetailPreview) {
        out << "\nDETAIL DIFF PREVIEW\n";
        out << "High Detail mode: " << m_totalObjects << " objects included.\n";
        out << "Low Detail mode: " << m_lowDetailObjects << " objects included.\n";
        out << "Hidden by LDM: " << m_highDetailObjects << " High Detail objects.\n";
    }

    if (m_hasUndo) {
        out << "\nUndo snapshot available for the last HD change.";
    }

    out << "\n\nPOTENTIAL DUPLICATES";
    out << "\nUse the selectable rows below to choose candidate groups.";
    out << "\nCandidates are suggestions, not proof of accidental duplication.";
    out << "\nNo objects are deleted by this tool.";

    m_reportLabel->setString(out.str().c_str());
}

void OptimizerPopup::rebuildCandidateList() {
    if (!m_scrollContent) {
        return;
    }

    if (m_candidateMenu) {
        m_candidateMenu->removeFromParentAndCleanup(true);
        m_candidateMenu = nullptr;
    }
    if (m_reportLabel) {
        m_reportLabel->removeFromParentAndCleanup(true);
        m_reportLabel = nullptr;
    }

    m_reportLabel = CCLabelBMFont::create("Optimizer scan", "chatFont.fnt");
    if (!m_reportLabel) {
        return;
    }
    m_reportLabel->setAnchorPoint({ 0.f, 1.f });
    m_reportLabel->setAlignment(kCCTextAlignmentLeft);
    m_reportLabel->setWidth(345.f);
    m_reportLabel->setScale(0.52f);

    constexpr size_t kMaxRows = 40;
    size_t const rowCount = std::min(m_candidates.size(), kMaxRows);
    float const rowHeight = 27.f;
    float const listHeight = static_cast<float>(rowCount) * rowHeight;
    float const summaryHeight = 220.f;
    float const contentHeight = summaryHeight + listHeight + 12.f;

    m_scrollContent->setContentSize({ 360.f, contentHeight });
    m_reportLabel->setPosition({ 7.f, contentHeight - 7.f });
    m_scrollContent->addChild(m_reportLabel);

    m_candidateMenu = CCMenu::create();
    if (!m_candidateMenu) {
        return;
    }
    m_candidateMenu->setPosition({ 180.f, listHeight * 0.5f });

    for (size_t i = 0; i < rowCount; ++i) {
        auto const& candidate = m_candidates[i];

        std::ostringstream label;
        label << (candidate.selected ? "Deselect " : "Select ")
              << "#" << (i + 1)
              << "  ID " << candidate.objectID
              << "  (" << candidate.objects.size() << " matches)";

        auto* button = makeOptimizerButton(
            label.str().c_str(),
            this,
            menu_selector(OptimizerPopup::onToggleCandidate),
            candidate.selected ? "GJ_button_01.png" : "GJ_button_01.png",
            320.f
        );
        if (!button) {
            continue;
        }

        button->setTag(static_cast<int>(i));
        button->setPosition({
            0.f,
            (listHeight * 0.5f) - (static_cast<float>(i) * rowHeight) - (rowHeight * 0.5f)
        });
        m_candidateMenu->addChild(button);
    }

    m_scrollContent->addChild(m_candidateMenu);
}

void OptimizerPopup::onRescan(CCObject*) {
    scanLevel();
    rebuildCandidateList();
    refreshReport();
}

void OptimizerPopup::onToggleCandidate(CCObject* sender) {
    auto* node = typeinfo_cast<CCNode*>(sender);
    if (!node) {
        return;
    }

    int const index = node->getTag();
    if (index < 0 || static_cast<size_t>(index) >= m_candidates.size()) {
        return;
    }

    m_candidates[static_cast<size_t>(index)].selected =
        !m_candidates[static_cast<size_t>(index)].selected;

    rebuildCandidateList();
    refreshReport();
}

void OptimizerPopup::onSelectAll(CCObject*) {
    for (auto& candidate : m_candidates) {
        candidate.selected = true;
    }
    rebuildCandidateList();
    refreshReport();
}

void OptimizerPopup::onClearSelection(CCObject*) {
    for (auto& candidate : m_candidates) {
        candidate.selected = false;
    }
    rebuildCandidateList();
    refreshReport();
}

void OptimizerPopup::onToggleDetailPreview(CCObject*) {
    m_showDetailPreview = !m_showDetailPreview;
    refreshReport();
}

void OptimizerPopup::onMarkSelectedHighDetail(CCObject*) {
    unsigned selectedExtras = 0;
    for (auto const& candidate : m_candidates) {
        if (candidate.selected && candidate.objects.size() > 1) {
            selectedExtras += static_cast<unsigned>(candidate.objects.size() - 1);
        }
    }

    if (selectedExtras == 0) {
        FLAlertLayer::create(
            "Nothing selected",
            "Select one or more duplicate groups first.",
            "OK"
        )->show();
        return;
    }

    std::ostringstream message;
    message << "Mark " << selectedExtras
            << " additional object copy/copies as High Detail?\n\n"
            << "They will be excluded from Low Detail Mode.\n"
            << "An in-memory undo snapshot will be created first.";

    auto* self = this;
    createQuickPopup(
        "Confirm detail change",
        message.str(),
        "Cancel",
        "Apply",
        [self](FLAlertLayer*, bool confirmed) {
            if (confirmed && self) {
                self->applySelectedHighDetail();
            }
        }
    );
}

void OptimizerPopup::applySelectedHighDetail() {
    // Snapshot every selected object before changing the first flag.
    m_undoState.clear();

    for (auto const& candidate : m_candidates) {
        if (!candidate.selected) {
            continue;
        }

        // Keep the first object in each matched group; mark only extra copies.
        for (size_t i = 1; i < candidate.objects.size(); ++i) {
            auto* object = candidate.objects[i];
            if (!object) {
                continue;
            }

            // TODO(VERIFY-BINDINGS): verify GameObject::m_isHighDetail against
            // the generated Geode v6.2.1 headers before changing this field.
            m_undoState.push_back({ object, object->m_isHighDetail });
        }
    }

    m_hasUndo = !m_undoState.empty();

    for (auto const& state : m_undoState) {
        if (state.object) {
            state.object->m_isHighDetail = true;
        }
    }

    scanLevel();
    rebuildCandidateList();
    refreshReport();

    FLAlertLayer::create(
        "Optimization applied",
        "Selected extra copies are now marked High Detail. They will be hidden in Low Detail Mode.",
        "OK"
    )->show();
}

bool OptimizerPopup::restoreDetailBackup() {
    if (!m_hasUndo || m_undoState.empty()) {
        return false;
    }

    for (auto const& state : m_undoState) {
        if (state.object) {
            state.object->m_isHighDetail = state.wasHighDetail;
        }
    }

    m_undoState.clear();
    m_hasUndo = false;

    scanLevel();
    rebuildCandidateList();
    refreshReport();
    return true;
}

void OptimizerPopup::onUndo(CCObject*) {
    if (!restoreDetailBackup()) {
        FLAlertLayer::create(
            "Nothing to undo",
            "There is no High Detail change to undo.",
            "OK"
        )->show();
        return;
    }

    FLAlertLayer::create(
        "Undo complete",
        "The previous High Detail flags were restored.",
        "OK"
    )->show();
}
