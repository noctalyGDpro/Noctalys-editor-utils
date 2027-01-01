#include "SmartAlignmentPopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* alignmentButton(char const* text, CCObject* target, SEL_MenuHandler cb, float width = 78.f) {
    auto* sprite = ButtonSprite::create(text, width, true, "bigFont.fnt", "GJ_button_01.png", 26.f, 0.62f);
    return sprite ? CCMenuItemSpriteExtra::create(sprite, target, cb) : nullptr;
}
}

SmartAlignmentPopup* SmartAlignmentPopup::create() {
    auto* popup = new SmartAlignmentPopup();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool SmartAlignmentPopup::init() {
    if (!Popup::init(430.f, 315.f)) return false;
    setTitle("Smart Object Alignment");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 430.f, 315.f, "Smart Object Alignment", "This tool has its own scrollable object list. Tap rows to choose which objects to edit; Select All chooses every listed object and Clear deselects them. Left/Right/Top/Bottom/Center align the chosen objects by their center positions. Spread X or Spread Y spaces at least three chosen objects evenly. Undo restores the last alignment or distribution.")) return false;
    scan();

    m_status = CCLabelBMFont::create("", "chatFont.fnt");
    if (!m_status) return false;
    m_status->setPosition({215.f, 278.f});
    m_status->setScale(0.48f);
    m_mainLayer->addChild(m_status);

    m_listLayer = CCLayer::create();
    if (!m_listLayer) return false;
    auto* scroll = extension::CCScrollView::create({390.f, 90.f}, m_listLayer);
    if (!scroll) return false;
    scroll->setDirection(extension::kCCScrollViewDirectionVertical);
    scroll->setPosition({20.f, 165.f});
    m_mainLayer->addChild(scroll);

    auto* menu = CCMenu::create();
    if (!menu) return false;
    menu->setPosition({0.f, 0.f});
    auto add = [&](char const* label, float x, float y, SEL_MenuHandler cb, float width=78.f) {
        auto* b = alignmentButton(label, this, cb, width);
        if (!b) return false;
        b->setPosition({x,y}); menu->addChild(b); return true;
    };
    if (!add("Select All",75,145,menu_selector(SmartAlignmentPopup::onSelectAll),92) ||
        !add("Clear",175,145,menu_selector(SmartAlignmentPopup::onClear),70) ||
        !add("Undo",255,145,menu_selector(SmartAlignmentPopup::onUndo),70) ||
        !add("Rescan",345,145,menu_selector(SmartAlignmentPopup::onClear),80) ||
        !add("Left",55,112,menu_selector(SmartAlignmentPopup::onAlignLeft)) ||
        !add("Right",145,112,menu_selector(SmartAlignmentPopup::onAlignRight)) ||
        !add("Top",235,112,menu_selector(SmartAlignmentPopup::onAlignTop)) ||
        !add("Bottom",325,112,menu_selector(SmartAlignmentPopup::onAlignBottom)) ||
        !add("Center X",95,77,menu_selector(SmartAlignmentPopup::onCenterX),92) ||
        !add("Center Y",205,77,menu_selector(SmartAlignmentPopup::onCenterY),92) ||
        !add("Spread X",95,42,menu_selector(SmartAlignmentPopup::onDistributeX),92) ||
        !add("Spread Y",205,42,menu_selector(SmartAlignmentPopup::onDistributeY),92)) return false;
    m_mainLayer->addChild(menu);
    rebuildRows();
    refreshStatus();
    return true;
}

void SmartAlignmentPopup::scan() {
    m_entries.clear();
    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) return;
    for (auto* object : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!object) continue;
        m_entries.push_back({object, object->getPosition(), false});
    }
}
void SmartAlignmentPopup::rebuildRows() {
    if (!m_listLayer) return;
    if (m_rows) { m_rows->removeFromParentAndCleanup(true); m_rows = nullptr; }
    m_rows = CCMenu::create();
    if (!m_rows) return;
    m_rows->setPosition({195.f, 0.f});
    auto const count = std::min<size_t>(m_entries.size(), 60);
    float const h = 24.f;
    m_listLayer->setContentSize({390.f, std::max(125.f, static_cast<float>(count)*h)});
    for (size_t i=0;i<count;++i) {
        auto const& e=m_entries[i];
        std::ostringstream s;
        s << (e.selected ? "[x] " : "[ ] ") << "Object " << (i+1)
          << "  (" << static_cast<int>(std::lround(e.original.x)) << ", "
          << static_cast<int>(std::lround(e.original.y)) << ")";
        auto* b=alignmentButton(s.str().c_str(),this,menu_selector(SmartAlignmentPopup::onToggleObject),340.f);
        if (!b) continue;
        b->setTag(static_cast<int>(i));
        b->setPosition({0.f, static_cast<float>(count)*h - (static_cast<float>(i)+0.5f)*h});
        m_rows->addChild(b);
    }
    m_listLayer->addChild(m_rows);
}
void SmartAlignmentPopup::refreshStatus() {
    if (!m_status) return;
    size_t n=0; for (auto const& e:m_entries) if(e.selected) ++n;
    std::ostringstream s; s << "Objects in editor: " << m_entries.size() << "    Selected: " << n
      << "\nChoose objects below, then align or distribute their center positions.";
    m_status->setString(s.str().c_str());
}
void SmartAlignmentPopup::onToggleObject(CCObject* sender) {
    auto* n=typeinfo_cast<CCNode*>(sender); if(!n) return;
    int i=n->getTag(); if(i<0 || static_cast<size_t>(i)>=m_entries.size()) return;
    m_entries[static_cast<size_t>(i)].selected=!m_entries[static_cast<size_t>(i)].selected;
    rebuildRows(); refreshStatus();
}
void SmartAlignmentPopup::onSelectAll(CCObject*) { for(auto& e:m_entries)e.selected=true; rebuildRows();refreshStatus(); }
void SmartAlignmentPopup::onClear(CCObject*) { scan(); rebuildRows(); refreshStatus(); }
void SmartAlignmentPopup::align(int mode) {
    std::vector<Entry*> chosen; for(auto& e:m_entries) if(e.selected && e.object) chosen.push_back(&e);
    if(chosen.size()<2) { FLAlertLayer::create("Alignment","Select at least two objects first.","OK")->show(); return; }
    float minX=chosen[0]->object->getPositionX(), maxX=minX, minY=chosen[0]->object->getPositionY(), maxY=minY;
    for(auto* e:chosen){auto p=e->object->getPosition();minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);minY=std::min(minY,p.y);maxY=std::max(maxY,p.y);}
    float target=0.f;
    if(mode==0) target=minX; else if(mode==1) target=maxX; else if(mode==2) target=maxY; else if(mode==3) target=minY; else if(mode==4) target=(minX+maxX)*.5f; else target=(minY+maxY)*.5f;
    m_undo.clear();
    for(auto* e:chosen){auto p=e->object->getPosition();m_undo.push_back({e->object,p});
        if(mode==0||mode==1||mode==4) e->object->setPosition({target,p.y});
        else e->object->setPosition({p.x,target});
    }
    FLAlertLayer::create("Alignment","Positions updated. Use Undo to restore the previous positions.","OK")->show();
}
void SmartAlignmentPopup::distribute(bool horizontal) {
    std::vector<GameObject*> chosen; for(auto& e:m_entries)if(e.selected&&e.object)chosen.push_back(e.object);
    if(chosen.size()<3){FLAlertLayer::create("Distribute","Select at least three objects.","OK")->show();return;}
    std::sort(chosen.begin(),chosen.end(),[horizontal](auto*a,auto*b){return horizontal?a->getPositionX()<b->getPositionX():a->getPositionY()<b->getPositionY();});
    float first=horizontal?chosen.front()->getPositionX():chosen.front()->getPositionY();
    float last=horizontal?chosen.back()->getPositionX():chosen.back()->getPositionY();
    m_undo.clear();
    for(size_t i=0;i<chosen.size();++i){auto* o=chosen[i];auto p=o->getPosition();m_undo.push_back({o,p});
        float v=first+(last-first)*static_cast<float>(i)/static_cast<float>(chosen.size()-1);
        o->setPosition(horizontal?CCPoint{v,p.y}:CCPoint{p.x,v});
    }
    FLAlertLayer::create("Distribute","Objects distributed evenly by center position. Use Undo to restore.","OK")->show();
}
void SmartAlignmentPopup::onAlignLeft(CCObject*){align(0);}
void SmartAlignmentPopup::onAlignRight(CCObject*){align(1);}
void SmartAlignmentPopup::onAlignTop(CCObject*){align(2);}
void SmartAlignmentPopup::onAlignBottom(CCObject*){align(3);}
void SmartAlignmentPopup::onCenterX(CCObject*){align(4);}
void SmartAlignmentPopup::onCenterY(CCObject*){align(5);}
void SmartAlignmentPopup::onDistributeX(CCObject*){distribute(true);}
void SmartAlignmentPopup::onDistributeY(CCObject*){distribute(false);}
void SmartAlignmentPopup::onUndo(CCObject*) {
    if(m_undo.empty()){FLAlertLayer::create("Undo","No alignment change to undo.","OK")->show();return;}
    for(auto const& item:m_undo)if(item.first)item.first->setPosition(item.second);
    m_undo.clear(); FLAlertLayer::create("Undo","Previous object positions restored.","OK")->show();
}
