#include "BeatMarkerTool.hpp"
#include "ToolHelp.hpp"

#include <Geode/binding/LevelEditorLayer.hpp>

#include <algorithm>
#include <cmath>
#include <sstream>

using namespace geode::prelude;

namespace {
    constexpr char const* kOverlayID = "noctaly-editor-utils-beat-markers";

    CCMenuItemSpriteExtra* makeButton(
        char const* title,
        CCObject* target,
        SEL_MenuHandler callback,
        char const* frame = "GJ_button_01.png",
        float width = 92.f
    ) {
        auto* sprite = ButtonSprite::create(
            title, width, true, "bigFont.fnt", frame, 28.f, 0.65f
        );
        if (!sprite) {
            return nullptr;
        }
        return CCMenuItemSpriteExtra::create(sprite, target, callback);
    }
}

class BeatMarkerOverlay final : public CCNode {
public:
    static BeatMarkerOverlay* create(
        float bpm,
        int offsetMs,
        int transientIntervalMs,
        float editorUnitsPerSecond
    ) {
        auto* ret = new BeatMarkerOverlay();
        if (ret && ret->init(bpm, offsetMs, transientIntervalMs, editorUnitsPerSecond)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(
        float bpm,
        int offsetMs,
        int transientIntervalMs,
        float editorUnitsPerSecond
    ) {
        if (!CCNode::init()) {
            return false;
        }

        auto* editor = LevelEditorLayer::get();
        if (!editor) {
            return false;
        }

        m_draw = CCDrawNode::create();
        if (!m_draw) {
            return false;
        }

        auto const size = editor->getContentSize();
        this->setContentSize(size);
        this->setPosition({ 0.f, 0.f });
        this->setID(kOverlayID);
        this->setZOrder(11000);
        this->addChild(m_draw);

        float const safeBpm = std::clamp(bpm, 30.f, 300.f);
        float const beatSeconds = 60.f / safeBpm;
        float const beatSpacing = beatSeconds * editorUnitsPerSecond;
        float const offsetUnits =
            (static_cast<float>(offsetMs) / 1000.f) * editorUnitsPerSecond;

        // Draw only visible editor-space guide lines. These are overlay graphics;
        // no GameObject, level string, or saved object array is modified.
        if (beatSpacing > 0.1f) {
            float firstBeat = std::fmod(offsetUnits, beatSpacing);
            if (firstBeat < 0.f) {
                firstBeat += beatSpacing;
            }

            int beatNumber = 0;
            for (float x = firstBeat; x <= size.width; x += beatSpacing) {
                auto const color = (beatNumber % 4 == 0)
                    ? ccColor4F{ 1.f, 0.35f, 0.25f, 0.90f }
                    : ccColor4F{ 0.20f, 0.75f, 1.f, 0.72f };

                m_draw->drawSegment(
                    { x, 0.f },
                    { x, size.height },
                    (beatNumber % 4 == 0) ? 1.8f : 1.0f,
                    color
                );
                ++beatNumber;
            }
        }

        if (transientIntervalMs > 0) {
            float const transientSpacing =
                (static_cast<float>(transientIntervalMs) / 1000.f) *
                editorUnitsPerSecond;
            if (transientSpacing > 0.1f) {
                int transientNumber = 0;
                for (float x = 0.f; x <= size.width; x += transientSpacing) {
                    m_draw->drawSegment(
                        { x, 0.f },
                        { x, size.height },
                        0.8f,
                        { 0.30f, 1.f, 0.55f, 0.60f }
                    );
                    ++transientNumber;
                    if (transientNumber > 2000) {
                        break;
                    }
                }
            }
        }

        return true;
    }

private:
    CCDrawNode* m_draw = nullptr;
};

BeatMarkerTool* BeatMarkerTool::create() {
    auto* popup = new BeatMarkerTool();
    if (popup && popup->init()) {
        popup->autorelease();
        return popup;
    }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool BeatMarkerTool::init() {
    if (!geode::Popup::init(360.f, 270.f)) {
        return false;
    }

    this->setTitle("Beat-Snap & Drop Markers");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 360.f, 270.f, "Beat-Snap & Drop Markers", "Set BPM to the song tempo. Offset moves the guide pattern earlier or later; Transient sets the spacing for green guide lines. Generate draws temporary guides over the editor, and Clear removes them. Red marks every fourth beat, blue marks beats, and green marks transients. These are approximate visual guides only; they do not edit level objects or audio.")) return false;

    m_summary = CCLabelBMFont::create("", "chatFont.fnt");
    if (!m_summary) {
        return false;
    }
    m_summary->setAlignment(kCCTextAlignmentCenter);
    m_summary->setPosition({ 180.f, 205.f });
    m_summary->setScale(0.55f);
    this->m_mainLayer->addChild(m_summary);

    auto* menu = CCMenu::create();
    if (!menu) {
        return false;
    }
    menu->setPosition({ 0.f, 0.f });

    auto add = [&](char const* title, float x, float y, SEL_MenuHandler callback) {
        auto* button = makeButton(title, this, callback);
        if (!button) {
            return false;
        }
        button->setPosition({ x, y });
        menu->addChild(button);
        return true;
    };

    if (!add("BPM -", 75.f, 155.f, menu_selector(BeatMarkerTool::onBpmDown)) ||
        !add("BPM +", 285.f, 155.f, menu_selector(BeatMarkerTool::onBpmUp)) ||
        !add("Offset -", 75.f, 112.f, menu_selector(BeatMarkerTool::onOffsetDown)) ||
        !add("Offset +", 285.f, 112.f, menu_selector(BeatMarkerTool::onOffsetUp)) ||
        !add("Transient -", 75.f, 69.f, menu_selector(BeatMarkerTool::onTransientDown)) ||
        !add("Transient +", 285.f, 69.f, menu_selector(BeatMarkerTool::onTransientUp))) {
        return false;
    }

    auto* generate = makeButton(
        "Generate", this, menu_selector(BeatMarkerTool::onGenerate),
        "GJ_button_01.png", 112.f
    );
    auto* clear = makeButton(
        "Clear", this, menu_selector(BeatMarkerTool::onClear),
        "GJ_button_01.png", 90.f
    );
    if (!generate || !clear) {
        return false;
    }
    generate->setPosition({ 125.f, 25.f });
    clear->setPosition({ 245.f, 25.f });
    menu->addChild(generate);
    menu->addChild(clear);

    this->m_mainLayer->addChild(menu);
    refreshSummary();
    return true;
}

void BeatMarkerTool::refreshSummary() {
    if (!m_summary) {
        return;
    }

    std::ostringstream out;
    out << "BPM: " << static_cast<int>(std::lround(m_bpm))
        << "     Offset: " << m_offsetMs << " ms\n"
        << "Transient interval: " << m_transientIntervalMs << " ms\n"
        << "Editor scale: " << static_cast<int>(m_editorUnitsPerSecond)
        << " units/sec (approx.)\n"
        << "Red: every 4th beat   Blue: beats   Green: transients";
    m_summary->setString(out.str().c_str());
}

void BeatMarkerTool::onBpmDown(CCObject*) {
    m_bpm = std::max(30.f, m_bpm - 1.f);
    refreshSummary();
}

void BeatMarkerTool::onBpmUp(CCObject*) {
    m_bpm = std::min(300.f, m_bpm + 1.f);
    refreshSummary();
}

void BeatMarkerTool::onOffsetDown(CCObject*) {
    m_offsetMs = std::max(-10000, m_offsetMs - 10);
    refreshSummary();
}

void BeatMarkerTool::onOffsetUp(CCObject*) {
    m_offsetMs = std::min(10000, m_offsetMs + 10);
    refreshSummary();
}

void BeatMarkerTool::onTransientDown(CCObject*) {
    m_transientIntervalMs = std::max(50, m_transientIntervalMs - 50);
    refreshSummary();
}

void BeatMarkerTool::onTransientUp(CCObject*) {
    m_transientIntervalMs = std::min(5000, m_transientIntervalMs + 50);
    refreshSummary();
}

void BeatMarkerTool::onGenerate(CCObject*) {
    auto* editor = LevelEditorLayer::get();
    if (!editor) {
        FLAlertLayer::create(
            "Beat Markers",
            "Open a level in the editor before generating markers.",
            "OK"
        )->show();
        return;
    }

    if (auto* existing = editor->getChildByID(kOverlayID)) {
        existing->removeFromParentAndCleanup(true);
    }

    auto* overlay = BeatMarkerOverlay::create(
        m_bpm, m_offsetMs, m_transientIntervalMs, m_editorUnitsPerSecond
    );
    if (!overlay) {
        FLAlertLayer::create(
            "Beat Markers",
            "The marker overlay could not be created.",
            "OK"
        )->show();
        return;
    }

    editor->addChild(overlay, 11000);
    FLAlertLayer::create(
        "Markers generated",
        "Beat and transient guide lines are displayed as a temporary overlay. They do not modify saved level objects.",
        "OK"
    )->show();
}

void BeatMarkerTool::onClear(CCObject*) {
    auto* editor = LevelEditorLayer::get();
    if (editor) {
        if (auto* existing = editor->getChildByID(kOverlayID)) {
            existing->removeFromParentAndCleanup(true);
        }
    }

    FLAlertLayer::create(
        "Beat Markers",
        "Temporary marker overlay cleared.",
        "OK"
    )->show();
}
