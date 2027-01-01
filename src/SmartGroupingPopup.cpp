#include "SmartGroupingPopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace {
std::vector<SmartGroupingPopup::Group> s_groups;
CCMenuItemSpriteExtra* groupButton(char const* label, CCObject* target, SEL_MenuHandler cb, float width=100.f) {
    auto* sprite = ButtonSprite::create(label, width, true, "bigFont.fnt", "GJ_button_01.png", 26.f, 0.6f);
    return sprite ? CCMenuItemSpriteExtra::create(sprite, target, cb) : nullptr;
}
}

SmartGroupingPopup* SmartGroupingPopup::create() {
    auto* popup = new SmartGroupingPopup();
    if (popup && popup->init()) { popup->autorelease(); return popup; }
    CC_SAFE_DELETE(popup);
    return nullptr;
}

bool SmartGroupingPopup::init() {
    if (!Popup::init(390.f, 295.f)) return false;
    setTitle("Smart Object Grouping");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 390.f, 295.f, "Smart Object Grouping", "Choose at least two objects in this tool’s list, then tap Make Group. Select Group highlights the active group. The direction buttons move all members together. Ungroup removes the temporary grouping but keeps every object. Groups exist only for this editor session and are not saved into the level.")) return false;
    m_groups = s_groups;
    scan();

    m_status = CCLabelBMFont::create("", "chatFont.fnt");
    if (!m_status) return false;
    m_status->setPosition({195.f, 257.f});
    m_status->setScale(0.48f);
    m_status->setAlignment(kCCTextAlignmentCenter);
    m_mainLayer->addChild(m_status);

    m_listLayer = CCLayer::create();
    if (!m_listLayer) return false;
    auto* scroll = extension::CCScrollView::create({350.f, 100.f}, m_listLayer);
    if (!scroll) return false;
    scroll->setDirection(extension::kCCScrollViewDirectionVertical);
    scroll->setPosition({20.f, 130.f});
    m_mainLayer->addChild(scroll);

    auto* menu = CCMenu::create();
    if (!menu) return false;
    menu->setPosition({0.f,0.f});
    auto add=[&](char const* label,float x,float y,SEL_MenuHandler cb,float w=92.f){
        auto* b=groupButton(label,this,cb,w); if(!b)return false;
        b->setPosition({x,y});menu->addChild(b);return true;
    };
    if(!add("Make Group",75,118,menu_selector(SmartGroupingPopup::onMakeGroup),110)||
       !add("Select Group",195,118,menu_selector(SmartGroupingPopup::onSelectGroup),110)||
       !add("Ungroup",315,118,menu_selector(SmartGroupingPopup::onUngroup),92)||
       !add("Left",65,65,menu_selector(SmartGroupingPopup::onMoveLeft),70)||
       !add("Right",145,65,menu_selector(SmartGroupingPopup::onMoveRight),70)||
       !add("Up",225,65,menu_selector(SmartGroupingPopup::onMoveUp),70)||
       !add("Down",305,65,menu_selector(SmartGroupingPopup::onMoveDown),70)) return false;
    m_mainLayer->addChild(menu);
    rebuild(); updateStatus();
    return true;
}
void SmartGroupingPopup::scan() {
    m_editorObjects.clear(); m_selected.clear();
    auto* editor=LevelEditorLayer::get();
    if(editor && editor->m_objects) {
        for(auto* obj:CCArrayExt<GameObject*>(editor->m_objects)) if(obj) {
            m_editorObjects.push_back(obj); m_selected.push_back(false);
        }
    }
}
void SmartGroupingPopup::rebuild() {
    if(!m_listLayer)return;
    if(m_rows){m_rows->removeFromParentAndCleanup(true);m_rows=nullptr;}
    m_rows=CCMenu::create(); if(!m_rows)return;
    m_rows->setPosition({175.f,0.f});
    size_t count=std::min<size_t>(m_editorObjects.size(),45);
    m_listLayer->setContentSize({350.f,std::max(125.f,static_cast<float>(count)*23.f)});
    for(size_t i=0;i<count;++i) {
        std::ostringstream label;
        label<<(m_selected[i]?"[x] ":"[ ] ")<<"Object "<<(i+1);
        auto* b=groupButton(label.str().c_str(),this,menu_selector(SmartGroupingPopup::onToggle),320.f);
        if(!b)continue;
        b->setTag(static_cast<int>(i));
        b->setPosition({0.f,static_cast<float>(count)*23.f-(static_cast<float>(i)+.5f)*23.f});
        m_rows->addChild(b);
    }
    m_listLayer->addChild(m_rows);
}
void SmartGroupingPopup::updateStatus() {
    if(!m_status)return;
    size_t selected=0;for(bool v:m_selected)if(v)++selected;
    std::ostringstream s;
    s<<"Editor objects: "<<m_editorObjects.size()<<" | Selected: "<<selected
     <<" | Groups: "<<m_groups.size();
    if(m_activeGroup>=0&&static_cast<size_t>(m_activeGroup)<m_groups.size())
        s<<"\nActive: "<<m_groups[m_activeGroup].name<<" ("<<m_groups[m_activeGroup].objects.size()<<" objects)";
    else s<<"\nSelect objects, then create a group.";
    m_status->setString(s.str().c_str());
}
void SmartGroupingPopup::onToggle(CCObject* sender) {
    auto* node=typeinfo_cast<CCNode*>(sender);if(!node)return;
    int i=node->getTag();if(i<0||static_cast<size_t>(i)>=m_selected.size())return;
    m_selected[static_cast<size_t>(i)]=!m_selected[static_cast<size_t>(i)];
    rebuild();updateStatus();
}
void SmartGroupingPopup::onMakeGroup(CCObject*) {
    Group group;
    for(size_t i=0;i<m_editorObjects.size();++i)if(m_selected[i])group.objects.push_back(m_editorObjects[i]);
    if(group.objects.size()<2){FLAlertLayer::create("Grouping","Select at least two objects first.","OK")->show();return;}
    group.name="Group "+std::to_string(m_groups.size()+1);
    m_groups.push_back(group);s_groups=m_groups;m_activeGroup=static_cast<int>(m_groups.size()-1);
    std::fill(m_selected.begin(),m_selected.end(),false);
    rebuild();updateStatus();
    FLAlertLayer::create("Grouping","Group created for this editor session.","OK")->show();
}
void SmartGroupingPopup::onSelectGroup(CCObject*) {
    if(m_activeGroup<0||static_cast<size_t>(m_activeGroup)>=m_groups.size()){
        FLAlertLayer::create("Grouping","Create a group first.","OK")->show();return;
    }
    std::fill(m_selected.begin(),m_selected.end(),false);
    for(auto* obj:m_groups[m_activeGroup].objects)
        for(size_t i=0;i<m_editorObjects.size();++i)if(m_editorObjects[i]==obj)m_selected[i]=true;
    rebuild();updateStatus();
}
void SmartGroupingPopup::onUngroup(CCObject*) {
    if(m_activeGroup<0||static_cast<size_t>(m_activeGroup)>=m_groups.size()){
        FLAlertLayer::create("Grouping","Choose a group first.","OK")->show();return;
    }
    m_groups.erase(m_groups.begin()+m_activeGroup);s_groups=m_groups;
    m_activeGroup=m_groups.empty()?-1:std::min(m_activeGroup,static_cast<int>(m_groups.size()-1));
    updateStatus();
}
void SmartGroupingPopup::onMoveLeft(CCObject*) { 
    if(m_activeGroup<0||static_cast<size_t>(m_activeGroup)>=m_groups.size())return;
    for(auto* o:m_groups[m_activeGroup].objects)if(o)o->setPositionX(o->getPositionX()-1.f);
}
void SmartGroupingPopup::onMoveRight(CCObject*) {
    if(m_activeGroup<0||static_cast<size_t>(m_activeGroup)>=m_groups.size())return;
    for(auto* o:m_groups[m_activeGroup].objects)if(o)o->setPositionX(o->getPositionX()+1.f);
}
void SmartGroupingPopup::onMoveUp(CCObject*) {
    if(m_activeGroup<0||static_cast<size_t>(m_activeGroup)>=m_groups.size())return;
    for(auto* o:m_groups[m_activeGroup].objects)if(o)o->setPositionY(o->getPositionY()+1.f);
}
void SmartGroupingPopup::onMoveDown(CCObject*) {
    if(m_activeGroup<0||static_cast<size_t>(m_activeGroup)>=m_groups.size())return;
    for(auto* o:m_groups[m_activeGroup].objects)if(o)o->setPositionY(o->getPositionY()-1.f);
}
