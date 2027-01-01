#include "BatchTransformPopup.hpp"
#include "SelectedObjects.hpp"
#include "ToolHelp.hpp"
#include <sstream>
using namespace geode::prelude;
namespace {
CCMenuItemSpriteExtra* btButton(char const* text, CCObject* target, SEL_MenuHandler callback, float width=88.f) {
    auto* sprite=ButtonSprite::create(text,width,true,"bigFont.fnt","GJ_button_01.png",26.f,.62f);
    return sprite ? CCMenuItemSpriteExtra::create(sprite,target,callback) : nullptr;
}
}
BatchTransformPopup* BatchTransformPopup::create(){auto*p=new BatchTransformPopup();if(p&&p->init()){p->autorelease();return p;}CC_SAFE_DELETE(p);return nullptr;}
bool BatchTransformPopup::init(){
    if(!Popup::init(350.f,270.f))return false;setTitle("Batch Position Nudge");
    if(!noctaly::ui::addToolHelpButton(m_mainLayer,350.f,270.f,"Batch Position Nudge","Moves only the objects currently selected in the Geometry Dash editor. Select objects on the level BEFORE opening this tool. Press Preview to capture that selection, choose a movement step, then tap a direction. Undo restores the positions from the last move. If you change the step, preview again."))return false;
    m_info=CCLabelBMFont::create("","chatFont.fnt");if(!m_info)return false;m_info->setPosition({175,207});m_info->setScale(.55f);m_info->setAlignment(kCCTextAlignmentCenter);m_mainLayer->addChild(m_info);
    auto*m=CCMenu::create();if(!m)return false;m->setPosition({0,0});
    auto add=[&](char const*t,float x,float y,SEL_MenuHandler cb,float w=88.f){auto*b=btButton(t,this,cb,w);if(!b)return false;b->setPosition({x,y});m->addChild(b);return true;};
    if(!add("Step",175,155,menu_selector(BatchTransformPopup::onStep))||!add("Preview",90,110,menu_selector(BatchTransformPopup::onPreview),100)||!add("Left",70,55,menu_selector(BatchTransformPopup::onLeft))||!add("Right",155,55,menu_selector(BatchTransformPopup::onRight))||!add("Up",240,55,menu_selector(BatchTransformPopup::onUp))||!add("Undo",175,18,menu_selector(BatchTransformPopup::onUndo)))return false;
    m_mainLayer->addChild(m);refresh();return true;
}
void BatchTransformPopup::refresh(){if(!m_info)return;std::ostringstream s;s<<"Currently selected: "<<noctaly::selection::getSelectedObjects().size()<<" objects\nPreview snapshot: "<<m_targets.size()<<" objects\nMovement step: "<<m_step<<" editor units\nSelect objects in the editor, then Preview.";m_info->setString(s.str().c_str());}
void BatchTransformPopup::onStep(CCObject*){m_step=m_step==1.f?5.f:(m_step==5.f?10.f:1.f);m_preview=false;m_targets.clear();refresh();}
void BatchTransformPopup::onPreview(CCObject*){m_targets=noctaly::selection::getSelectedObjects();m_preview=!m_targets.empty();refresh();FLAlertLayer::create("Nudge Preview",m_preview?("Ready to move "+std::to_string(m_targets.size())+" selected objects. Nothing changed yet.").c_str():"No objects are selected. Close this tool, select objects on the level, and preview again.","OK")->show();}
void BatchTransformPopup::move(float x,float y){if(!m_preview||m_targets.empty()){FLAlertLayer::create("Preview Required","Select objects and press Preview before moving them.","OK")->show();return;}m_undo.clear();for(auto*o:m_targets)if(o){auto p=o->getPosition();m_undo.push_back({o,p});o->setPosition({p.x+x*m_step,p.y+y*m_step});}auto n=m_undo.size();m_targets.clear();m_preview=false;refresh();FLAlertLayer::create("Nudge Complete",("Moved "+std::to_string(n)+" selected objects. Use Undo to restore their positions.").c_str(),"OK")->show();}
void BatchTransformPopup::onLeft(CCObject*){move(-1,0);}void BatchTransformPopup::onRight(CCObject*){move(1,0);}void BatchTransformPopup::onUp(CCObject*){move(0,1);}void BatchTransformPopup::onDown(CCObject*){move(0,-1);}
void BatchTransformPopup::onUndo(CCObject*){if(m_undo.empty()){FLAlertLayer::create("Undo","There is no nudge to undo.","OK")->show();return;}for(auto const&i:m_undo)if(i.first)i.first->setPosition(i.second);m_undo.clear();refresh();FLAlertLayer::create("Undo","The previous positions were restored.","OK")->show();}
