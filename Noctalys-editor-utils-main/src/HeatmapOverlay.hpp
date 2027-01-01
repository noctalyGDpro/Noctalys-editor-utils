#pragma once

#include <Geode/Geode.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <array>
#include <cstddef>

class HeatmapOverlay final : public cocos2d::CCNode {
public:
    static HeatmapOverlay* create();
    static bool toggleForCurrentEditor();
    static void refreshForCurrentEditor();

    bool init() override;
    void refresh();

private:
    static constexpr int kColumns = 10;
    static constexpr int kRows = 7;
    static constexpr int kCellCount = kColumns * kRows;

    cocos2d::CCDrawNode* m_heatLayer = nullptr;
    cocos2d::CCDrawNode* m_gridLayer = nullptr;
    cocos2d::CCLabelBMFont* m_countLabel = nullptr;
    std::array<unsigned, kCellCount> m_density{};
    std::array<unsigned, kCellCount> m_zStacking{};
    unsigned m_totalObjects = 0;

    void drawHeatmap(cocos2d::CCSize const& size);
};
