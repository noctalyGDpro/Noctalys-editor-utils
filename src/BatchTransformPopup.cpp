#include "BatchTransformPopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <algorithm>
#include <sstream>
using namespace geode::prelude;
namespace {
CCMenuItemSpriteExtra* btButton(char const* t,CCObject* o,SEL_MenuHandler cb,float w=88.f){
 auto* s=ButtonSprite::create(t,w,true,"bigFont.fnt","GJ_button_01.png",26.f,.62f);
 return s?CCMenuItemSpriteExtra::create(s,o,cb):nullptr;
}}
BatchTransformPopup* BatchTransformPopup::create(){auto*p=new BatchTransformPopup();if(p&&p->init()){p->autorelease();return p;}CC_SAFE_DELETE(p);return nullptr;}
bool BatchTransformPopup::init(){
 if(!Popup::init(350.f,270.f))return false;setTitle("Batch Position Nudge");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 350.f, 270.f, "Batch Position Nudge", "Choose a target Object ID and movement step, then Preview. Use the direction buttons to move all matching objects. Undo restores their earlier positions. Test on a duplicate level first.")) return false;
 m_info=CCLabelBMFont::create("","chatFont.fnt");if(!m_info)return false;
 m_info->setPosition({175,207});m_info->setScale(.55f);m_info->setAlignment(kCCTextAlignmentCenter);m_mainLayer->addChild(m_info);
 auto*m=CCMenu::create();if(!m)return false;m->setPosition({0,0});
 auto add=[&](char const*t,float x,float y,SEL_MenuHandler cb,float w=88.f){auto*b=btButton(t,this,cb,w);if(!b)return false;b->setPosition({x,y});m->addChild(b);return true;};
 if(!add("ID -",70,155,menu_selector(BatchTransformPopup::onIDDown))||
 !add("ID +",280,155,menu_selector(BatchTransformPopup::onIDUp))||
 !add("Step",175,155,menu_selector(BatchTransformPopup::onStep))||
 !add("Preview",85,110,menu_selector(BatchTransformPopup::onPreview),100)||
 !add("Left",70,55,menu_selector(BatchTransformPopup::onLeft))||
 !add("Right",155,55,menu_selector(BatchTransformPopup::onRight))||
 !add("Up",240,55,menu_selector(BatchTransformPopup::onUp))||
 !add("Undo",175,18,menu_selector(BatchTransformPopup::onUndo)))return false;
 m_mainLayer->addChild(m);refresh();return true;
}
void BatchTransformPopup::refresh(){if(!m_info)return;int n=0;auto*e=LevelEditorLayer::get();if(e&&e->m_objects)for(auto*o:CCArrayExt<GameObject*>(e->m_objects))if(o&&o->m_objectID==m_objectID)++n;
 std::ostringstream s;s<<"Target Object ID: "<<m_objectID<<"\nMatching objects: "<<n<<"\nMove step: "<<m_step<<" editor units\nPreview first; then use direction buttons.";m_info->setString(s.str().c_str());}
void BatchTransformPopup::onIDDown(CCObject*){m_objectID=std::max(1,m_objectID-1);refresh();}
void BatchTransformPopup::onIDUp(CCObject*){m_objectID=std::min(99999,m_objectID+1);refresh();}
void BatchTransformPopup::onStep(CCObject*){m_step=m_step==1.f?5.f:(m_step==5.f?10.f:1.f);refresh();}
void BatchTransformPopup::onPreview(CCObject*){m_preview=true;refresh();FLAlertLayer::create("Batch Preview","The matching-object count is shown above. No objects have moved.","OK")->show();}
void BatchTransformPopup::move(float x,float y){
 if(!m_preview){FLAlertLayer::create("Preview Required","Press Preview before moving objects.","OK")->show();return;}
 auto*e=LevelEditorLayer::get();if(!e||!e->m_objects)return;
 m_undo.clear();int n=0;for(auto*o:CCArrayExt<GameObject*>(e->m_objects))if(o&&o->m_objectID==m_objectID){auto p=o->getPosition();m_undo.push_back({o,p});o->setPosition({p.x+x*m_step,p.y+y*m_step});++n;}
 m_preview=false;refresh();FLAlertLayer::create("Batch Nudge",("Moved "+std::to_string(n)+" matching objects.").c_str(),"OK")->show();
}
void BatchTransformPopup::onLeft(CCObject*){move(-1,0);}void BatchTransformPopup::onRight(CCObject*){move(1,0);}
void BatchTransformPopup::onUp(CCObject*){move(0,1);}void BatchTransformPopup::onDown(CCObject*){move(0,-1);}
void BatchTransformPopup::onUndo(CCObject*){if(m_undo.empty()){FLAlertLayer::create("Undo","Nothing to undo.","OK")->show();return;}for(auto const&i:m_undo)if(i.first)i.first->setPosition(i.second);m_undo.clear();refresh();}
