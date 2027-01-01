#include "SyncCalibratorPopup.hpp"
#include "ToolHelp.hpp"
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* syncButton(char const* label, CCObject* target, SEL_MenuHandler callback, float width = 94.f) {
    auto* sprite = ButtonSprite::create(label, width, true, "bigFont.fnt",
        "GJ_button_01.png", 28.f, 0.62f);
    if (!sprite) return nullptr;
    return CCMenuItemSpriteExtra::create(sprite, target, callback);
}
}

SyncCalibratorPopup* SyncCalibratorPopup::create() {
    auto* popup = new SyncCalibratorPopup();
    if (popup && popup->init()) {
        popup->autorelease();
        return popup;
    }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool SyncCalibratorPopup::init() {
    if (!Popup::init(340.f, 270.f)) return false;
    setTitle("NONG & Mashup Sync Calibrator");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 340.f, 270.f, "NONG & Mashup Sync Calibrator", "This is a timing calculator, not an audio control. +10/+100 ms moves the preview later; -10/-100 ms moves it earlier. Save stores the value for this popup session, Restore returns to that saved value, Reset sets it to zero, and Next Checkpoint cycles through four reference steps. It does not change song playback or NONG files.")) return false;

    m_summary = CCLabelBMFont::create("", "chatFont.fnt");
    if (!m_summary) return false;
    m_summary->setAlignment(kCCTextAlignmentCenter);
    m_summary->setPosition({170.f, 205.f});
    m_summary->setScale(0.55f);
    m_mainLayer->addChild(m_summary);

    auto* menu = CCMenu::create();
    if (!menu) return false;
    menu->setPosition({0.f, 0.f});

    auto add = [&](char const* label, float x, float y, SEL_MenuHandler cb, float width = 94.f) {
        auto* b = syncButton(label, this, cb, width);
        if (!b) return false;
        b->setPosition({x, y});
        menu->addChild(b);
        return true;
    };

    if (!add("-10 ms", 75.f, 150.f, menu_selector(SyncCalibratorPopup::onNudgeSmallBack)) ||
        !add("+10 ms", 265.f, 150.f, menu_selector(SyncCalibratorPopup::onNudgeSmallForward)) ||
        !add("-100 ms", 75.f, 108.f, menu_selector(SyncCalibratorPopup::onNudgeLargeBack)) ||
        !add("+100 ms", 265.f, 108.f, menu_selector(SyncCalibratorPopup::onNudgeLargeForward)) ||
        !add("Save", 65.f, 48.f, menu_selector(SyncCalibratorPopup::onSave), 76.f) ||
        !add("Restore", 170.f, 48.f, menu_selector(SyncCalibratorPopup::onRestore), 86.f) ||
        !add("Reset", 275.f, 48.f, menu_selector(SyncCalibratorPopup::onReset), 76.f) ||
        !add("Next Checkpoint", 170.f, 12.f, menu_selector(SyncCalibratorPopup::onNextCheckpoint), 132.f)) {
        return false;
    }

    m_mainLayer->addChild(menu);
    refreshSummary();
    return true;
}

void SyncCalibratorPopup::refreshSummary() {
    if (!m_summary) return;
    std::ostringstream out;
    out << "Preview offset: " << (m_offsetMs > 0 ? "+" : "") << m_offsetMs << " ms\n"
        << "Saved offset: " << (m_savedOffsetMs > 0 ? "+" : "") << m_savedOffsetMs << " ms\n"
        << "Preview checkpoint: " << m_checkpoint << " of 4\n"
        << "Positive = later    Negative = earlier\n"
        << "Preview only; does not change song playback.";
    m_summary->setString(out.str().c_str());
}

void SyncCalibratorPopup::onNudgeSmallBack(CCObject*) { m_offsetMs = std::max(-10000, m_offsetMs - 10); refreshSummary(); }
void SyncCalibratorPopup::onNudgeSmallForward(CCObject*) { m_offsetMs = std::min(10000, m_offsetMs + 10); refreshSummary(); }
void SyncCalibratorPopup::onNudgeLargeBack(CCObject*) { m_offsetMs = std::max(-10000, m_offsetMs - 100); refreshSummary(); }
void SyncCalibratorPopup::onNudgeLargeForward(CCObject*) { m_offsetMs = std::min(10000, m_offsetMs + 100); refreshSummary(); }
void SyncCalibratorPopup::onSave(CCObject*) {
    m_savedOffsetMs = m_offsetMs;
    refreshSummary();
    FLAlertLayer::create("Sync Calibrator", "Current offset saved for this popup session.", "OK")->show();
}
void SyncCalibratorPopup::onRestore(CCObject*) { m_offsetMs = m_savedOffsetMs; refreshSummary(); }
void SyncCalibratorPopup::onReset(CCObject*) { m_offsetMs = 0; m_savedOffsetMs = 0; refreshSummary(); }
void SyncCalibratorPopup::onNextCheckpoint(CCObject*) {
    m_checkpoint = (m_checkpoint % 4) + 1;
    refreshSummary();
}
