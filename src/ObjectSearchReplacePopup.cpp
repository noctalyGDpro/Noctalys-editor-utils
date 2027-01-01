#include "ObjectSearchReplacePopup.hpp"
#include "SelectedObjects.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>

using namespace geode::prelude;

namespace {
CCMenuItemSpriteExtra* srButton(char const* label, CCObject* target, SEL_MenuHandler cb, float width=92.f) {
    auto* sprite=ButtonSprite::create(label,width,true,"bigFont.fnt","GJ_button_01.png",27.f,0.62f);
    return sprite?CCMenuItemSpriteExtra::create(sprite,target,cb):nullptr;
}
}
ObjectSearchReplacePopup* ObjectSearchReplacePopup::create() {
    auto* popup=new ObjectSearchReplacePopup();
    if(popup&&popup->init()){popup->autorelease();return popup;}
    CC_SAFE_DELETE(popup);return nullptr;
}
bool ObjectSearchReplacePopup::init() {
    if(!Popup::init(370.f,290.f))return false;
    setTitle("Object ID Search & Replace");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 370.f, 290.f, "Object ID Search & Replace", "Select the objects you want to change on the level first. This tool will change the Object ID of only those selected objects. Choose the new Object ID, press Preview to confirm the selection count, then Apply. Undo restores the previous IDs. Save the level to keep the changes.")) return false;
    m_report=CCLabelBMFont::create("Select objects in the editor, choose a new Object ID, then preview.","chatFont.fnt");
    if(!m_report)return false;
    m_report->setAlignment(kCCTextAlignmentCenter);
    m_report->setWidth(320.f);m_report->setScale(.58f);
    m_report->setPosition({185.f,215.f});m_mainLayer->addChild(m_report);
    auto* menu=CCMenu::create();if(!menu)return false;menu->setPosition({0,0});
    auto add=[&](char const* t,float x,float y,SEL_MenuHandler cb,float w=92.f){
        auto* b=srButton(t,this,cb,w);if(!b)return false;b->setPosition({x,y});menu->addChild(b);return true;
    };
    if(!add("New ID -",80,160,menu_selector(ObjectSearchReplacePopup::onReplaceDown))||
       !add("New ID +",290,160,menu_selector(ObjectSearchReplacePopup::onReplaceUp))||
       !add("Preview",80,55,menu_selector(ObjectSearchReplacePopup::onPreview),100)||
       !add("Apply",185,55,menu_selector(ObjectSearchReplacePopup::onApply),100)||
       !add("Undo",290,55,menu_selector(ObjectSearchReplacePopup::onUndo),90))return false;
    m_mainLayer->addChild(menu);refresh();return true;
}
void ObjectSearchReplacePopup::refresh(){
    if(!m_report)return;
    std::ostringstream s;
    s<<"New Object ID: "<<m_replaceID
     <<"\nSelected objects: "<<noctaly::selection::getSelectedObjects().size()
     <<"\nPreview count: "<<m_matches.size()
     <<"\n"<<(m_previewed?"Preview ready. Apply changes the selected objects’ Object ID.":"Press Preview to capture the selected objects.")
     <<"\nOnly selected objects are changed. Group and color IDs stay the same.";
    m_report->setString(s.str().c_str());
}
void ObjectSearchReplacePopup::scan(){
    m_matches.clear();
    for(auto* obj:noctaly::selection::getSelectedObjects())
        if(obj)m_matches.push_back({obj,obj->m_objectID});
    m_previewed=true;
}
void ObjectSearchReplacePopup::onReplaceDown(CCObject*){m_replaceID=std::max(1,m_replaceID-1);refresh();}
void ObjectSearchReplacePopup::onReplaceUp(CCObject*){m_replaceID=std::min(99999,m_replaceID+1);refresh();}
void ObjectSearchReplacePopup::onPreview(CCObject*){scan();refresh();FLAlertLayer::create("Selection Preview",("Selected "+std::to_string(m_matches.size())+" objects ready. No changes made.").c_str(),"OK")->show();}
void ObjectSearchReplacePopup::onApply(CCObject*){
    if(!m_previewed)scan();
    if(m_matches.empty()){refresh();FLAlertLayer::create("Replace","No selected objects found. Select objects in the editor, then Preview again.","OK")->show();return;}
    m_undo=m_matches;
    for(auto const& match:m_matches)if(match.object)match.object->m_objectID=m_replaceID;
    size_t count=m_matches.size();m_matches.clear();m_previewed=false;refresh();
    FLAlertLayer::create("Replace Complete",("Changed the Object ID on "+std::to_string(count)+" selected objects. Use Undo to restore them, then save the level to keep changes.").c_str(),"OK")->show();
}
void ObjectSearchReplacePopup::onUndo(CCObject*){
    if(m_undo.empty()){FLAlertLayer::create("Undo","No replacement to undo.","OK")->show();return;}
    for(auto const& match:m_undo)if(match.object)match.object->m_objectID=match.oldID;
    m_undo.clear();m_matches.clear();m_previewed=false;refresh();
    FLAlertLayer::create("Undo","Previous object IDs restored.","OK")->show();
}
