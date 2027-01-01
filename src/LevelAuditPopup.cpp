#include "LevelAuditPopup.hpp"
#include "ToolHelp.hpp"
#include <Geode/binding/LevelEditorLayer.hpp>
#include <map>
#include <sstream>
#include <algorithm>
using namespace geode::prelude;
LevelAuditPopup* LevelAuditPopup::create(){auto*p=new LevelAuditPopup();if(p&&p->init()){p->autorelease();return p;}CC_SAFE_DELETE(p);return nullptr;}
bool LevelAuditPopup::init(){
 if(!Popup::init(390.f,300.f))return false;setTitle("Level Object Audit");
    if (!noctaly::ui::addToolHelpButton(m_mainLayer, 390.f, 300.f, "Level Object Audit", "This is a read-only report of total objects, unique Object IDs, High Detail counts, common IDs, and approximate position bounds. Press Rescan after making edits. It does not modify the level.")) return false;
 m_report=CCLabelBMFont::create("Scanning...","chatFont.fnt");if(!m_report)return false;
 m_report->setAnchorPoint({0,1});m_report->setAlignment(kCCTextAlignmentLeft);m_report->setWidth(340);m_report->setScale(.53f);m_report->setPosition({25,245});m_mainLayer->addChild(m_report);
 auto*m=CCMenu::create();if(!m)return false;auto*s=ButtonSprite::create("Rescan",90,true,"bigFont.fnt","GJ_button_05.png",28,.65f);
 if(!s)return false;auto*b=CCMenuItemSpriteExtra::create(s,this,menu_selector(LevelAuditPopup::onRescan));b->setPosition({195,35});m->addChild(b);m_mainLayer->addChild(m);
 scan();return true;
}
void LevelAuditPopup::scan(){
 auto*e=LevelEditorLayer::get();if(!m_report)return;
 if(!e||!e->m_objects){m_report->setString("No active editor level found.");return;}
 std::map<int,int> counts;int total=0,hd=0;float minX=0,maxX=0,minY=0,maxY=0;bool first=true;
 for(auto*o:CCArrayExt<GameObject*>(e->m_objects)){if(!o)continue;++total;++counts[o->m_objectID];if(o->m_isHighDetail)++hd;
 auto p=o->getPosition();if(first){minX=maxX=p.x;minY=maxY=p.y;first=false;}else{minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);minY=std::min(minY,p.y);maxY=std::max(maxY,p.y);}}
 std::ostringstream s;s<<"LEVEL AUDIT\n\nTotal objects: "<<total<<"\nUnique object IDs: "<<counts.size()<<"\nHigh Detail objects: "<<hd<<"\nNormal objects: "<<(total-hd)<<"\n\nObject ID frequency (top 12):\n";
 std::vector<std::pair<int,int>> ranked(counts.begin(),counts.end());std::sort(ranked.begin(),ranked.end(),[](auto const&a,auto const&b){return a.second>b.second;});
 for(size_t i=0;i<std::min<size_t>(12,ranked.size());++i)s<<"ID "<<ranked[i].first<<": "<<ranked[i].second<<"\n";
 if(!first)s<<"\nPosition bounds: X "<<static_cast<int>(minX)<<" to "<<static_cast<int>(maxX)<<", Y "<<static_cast<int>(minY)<<" to "<<static_cast<int>(maxY);
 s<<"\nRead-only report; no level objects changed.";m_report->setString(s.str().c_str());
}
void LevelAuditPopup::onRescan(CCObject*){scan();}
