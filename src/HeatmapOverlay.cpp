#include "HeatmapOverlay.hpp"

#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <algorithm>
#include <cmath>
#include <sstream>

using namespace geode::prelude;

namespace {
    constexpr float kCellInset = 1.5f;

    cocos2d::ccColor4F colorForDensity(unsigned value, unsigned maximum) {
        if (value == 0 || maximum == 0) {
            return { 0.12f, 0.72f, 0.28f, 0.10f };
        }

        float const ratio = static_cast<float>(value) /
            static_cast<float>(maximum);

        if (ratio < 0.34f) {
            return { 0.15f, 0.78f, 0.35f, 0.28f };
        }
        if (ratio < 0.67f) {
            return { 0.95f, 0.72f, 0.12f, 0.42f };
        }
        return { 0.92f, 0.20f, 0.16f, 0.55f };
    }
}

HeatmapOverlay* HeatmapOverlay::create() {
    auto* ret = new HeatmapOverlay();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool HeatmapOverlay::init() {
    if (!CCNode::init()) {
        return false;
    }

    m_heatLayer = CCDrawNode::create();
    m_gridLayer = CCDrawNode::create();
    m_countLabel = CCLabelBMFont::create("Objects: 0", "chatFont.fnt");

    if (!m_heatLayer || !m_gridLayer || !m_countLabel) {
        return false;
    }

    this->addChild(m_heatLayer, 0);
    this->addChild(m_gridLayer, 1);

    m_countLabel->setAnchorPoint({ 0.f, 1.f });
    m_countLabel->setPosition({ 12.f, 0.f });
    m_countLabel->setScale(0.55f);
    this->addChild(m_countLabel, 2);

    this->setID("noctaly-editor-utils-heatmap");
    this->setTouchEnabled(false);
    this->setKeyboardEnabled(false);
    this->setZOrder(10000);
    return true;
}

bool HeatmapOverlay::toggleForCurrentEditor() {
    auto* editor = LevelEditorLayer::get();
    if (!editor) {
        log::warn("Heatmap toggle requested without an active LevelEditorLayer.");
        return false;
    }

    if (auto* existing = typeinfo_cast<HeatmapOverlay*>(
            editor->getChildByID("noctaly-editor-utils-heatmap"))) {
        existing->removeFromParentAndCleanup(true);
        return false;
    }

    auto* overlay = HeatmapOverlay::create();
    if (!overlay) {
        return false;
    }

    auto const size = editor->getContentSize();
    overlay->setPosition({ 0.f, 0.f });
    overlay->setContentSize(size);
    editor->addChild(overlay, 10000);
    overlay->refresh();
    return true;
}

void HeatmapOverlay::refreshForCurrentEditor() {
    auto* editor = LevelEditorLayer::get();
    if (!editor) {
        return;
    }

    if (auto* overlay = typeinfo_cast<HeatmapOverlay*>(
            editor->getChildByID("noctaly-editor-utils-heatmap"))) {
        overlay->refresh();
    }
}

void HeatmapOverlay::refresh() {
    m_density.fill(0);
    m_zStacking.fill(0);
    m_totalObjects = 0;

    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) {
        drawHeatmap(this->getContentSize());
        return;
    }

    auto const size = this->getContentSize();
    float const cellWidth = size.width / static_cast<float>(kColumns);
    float const cellHeight = size.height / static_cast<float>(kRows);

    // The editor's object collection is the only RobTop field used here.
    // Position and Z order are inherited Cocos2d-x CCNode properties.
    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object) {
            continue;
        }

        auto const position = object->getPosition();
        int column = static_cast<int>(std::floor(position.x / cellWidth));
        int row = static_cast<int>(std::floor(position.y / cellHeight));

        if (column < 0 || column >= kColumns || row < 0 || row >= kRows) {
            continue;
        }

        auto const index = static_cast<size_t>(row * kColumns + column);
        ++m_density[index];
        if (object->getZOrder() > 0) {
            ++m_zStacking[index];
        }
        ++m_totalObjects;
    }

    drawHeatmap(size);

    std::ostringstream text;
    text << "Objects: " << m_totalObjects << "  |  Grid: "
         << kColumns << "x" << kRows;
    m_countLabel->setString(text.str().c_str());
}

void HeatmapOverlay::drawHeatmap(cocos2d::CCSize const& size) {
    if (!m_heatLayer || !m_gridLayer) {
        return;
    }

    m_heatLayer->clear();
    m_gridLayer->clear();

    float const cellWidth = size.width / static_cast<float>(kColumns);
    float const cellHeight = size.height / static_cast<float>(kRows);
    unsigned maximum = 0;

    for (auto value : m_density) {
        maximum = std::max(maximum, value);
    }

    for (int row = 0; row < kRows; ++row) {
        for (int column = 0; column < kColumns; ++column) {
            auto const index = static_cast<size_t>(row * kColumns + column);
            float const left = static_cast<float>(column) * cellWidth + kCellInset;
            float const bottom = static_cast<float>(row) * cellHeight + kCellInset;
            float const right = static_cast<float>(column + 1) * cellWidth - kCellInset;
            float const top = static_cast<float>(row + 1) * cellHeight - kCellInset;

            auto const fill = colorForDensity(m_density[index], maximum);
            cocos2d::CCPoint vertices[] = {
                { left, bottom }, { right, bottom },
                { right, top }, { left, top }
            };
            m_heatLayer->drawPolygon(
                vertices, 4, fill,
                0.0f, { 0.35f, 0.85f, 1.0f, 0.22f }
            );

            if (m_zStacking[index] > 0) {
                float const markerSize = std::min(
                    5.f + static_cast<float>(m_zStacking[index]), 14.f
                );
                m_heatLayer->drawDot(
                    { right - markerSize, top - markerSize },
                    markerSize * 0.5f,
                    { 0.25f, 0.55f, 1.0f, 0.85f }
                );
            }
        }
    }

    cocos2d::ccColor4F const gridColor{ 0.75f, 0.85f, 1.0f, 0.28f };
    for (int column = 0; column <= kColumns; ++column) {
        float const x = static_cast<float>(column) * cellWidth;
        m_gridLayer->drawSegment(
            { x, 0.f }, { x, size.height }, 0.65f, gridColor
        );
    }
    for (int row = 0; row <= kRows; ++row) {
        float const y = static_cast<float>(row) * cellHeight;
        m_gridLayer->drawSegment(
            { 0.f, y }, { size.width, y }, 0.65f, gridColor
        );
    }
}
