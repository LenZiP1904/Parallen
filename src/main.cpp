#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include "Selection.hpp"
#include "EditorToolSelection.hpp"
using namespace geode::prelude;

class $modify(ParralenEditorUI, EditorUI) {
    CCArray* createCustomItems(){
        auto* items=EditorUI::createCustomItems();
        auto index=lenziptools::insertAfterMinus(this,items,true);
        if(index==UINT_MAX||lenziptools::hasSelector(items,lenziptools::parallenSelector))return items;
        auto* minus=typeinfo_cast<CCMenuItemSpriteExtra*>(m_customTabControls->objectAtIndex(3));
        auto* sprite=lenziptools::squareSprite(minus,"P");
        if(!sprite)return items;
        auto* button=CCMenuItemExt::createSpriteExtra(sprite,[this](auto){lenziptools::select(this,false);});
        if(!button)return items;
        button->setID(lenziptools::parallenSelector);
        lenziptools::matchButton(button,minus);
        lenziptools::registerSelector(this,lenziptools::parallenSelector,sprite);
        items->insertObject(button,index);
        return items;
    }
    void addParralenButton() {
        auto* warp=lenziptools::warpButton(this);
        if(!warp||!warp->getParent())return;
        auto* parent=warp->getParent();
        if(parent->getChildByID(lenziptools::parallenToolbar)){lenziptools::sync(this);return;}
        auto frame=CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName("edit_warpBtn_001.png");
        auto size=warp->getContentSize();
        auto sprite=CCNode::create();sprite->setContentSize(size);
        auto background=NineSlice::create("GJ_button_01.png");background->setContentSize(size);background->setPosition(size/2);sprite->addChild(background);
        if(auto text=parralen::uiAssets::sprite(parralen::uiAssets::toolbar)){text->setScale(frame->getOriginalSize().width/text->getContentSize().width);text->setPosition(size/2);sprite->addChild(text);}
        auto item=CCMenuItemExt::createSpriteExtra(sprite,[this](auto){
            if(parralen::inventory(m_editorLayer).rigs.empty()){
                if(auto p=parralen::SetupWindow::create(this))p->show();
            }else if(auto p=parralen::StartWindow::create(this))p->show();
        });
        item->setID(lenziptools::parallenToolbar);
        lenziptools::matchButton(item,warp);
        item->setPosition(lenziptools::toolbarSlot(warp));
        parent->addChild(item);
        lenziptools::sync(this);
    }
    void toggleMode(CCObject* sender){EditorUI::toggleMode(sender);lenziptools::sync(this);}
    bool init(LevelEditorLayer* layer) {
        if(!EditorUI::init(layer))return false;
        static bool probed=false;
        if(!probed){
            probed=true;
            if(auto probe=typeinfo_cast<EnterEffectObject*>(GameObject::createWithKey(3008))){
                probe->m_areaScaleX=1.0815f;probe->m_areaScaleY=1.234567f;
                auto saved=parralen::parse(probe->getSaveString(layer));
                log::info("Parallen precision probe: internal X={:.7f}, Y={:.7f}; native saved X={}, Y={}",probe->m_areaScaleX,probe->m_areaScaleY,saved[233],saved[235]);
            }
        }
        addParralenButton();return true;
    }
    void createMoveMenu() {
        EditorUI::createMoveMenu();
        addParralenButton();
    }
    void editObjectSpecial(int type){
        if(type==1&&parralen::openSelectedParallax(this))return;
        EditorUI::editObjectSpecial(type);
    }
    void editObject2(CCObject* sender){
        if(sender==m_editSpecialBtn&&parralen::openSelectedParallax(this))return;
        EditorUI::editObject2(sender);
    }
    void enableParralenEditSpecial(){
        if(m_editSpecialBtn&&parralen::selectedParallaxMarker(this)){
            m_editSpecialBtn->setEnabled(true);m_editSpecialBtn->m_animationEnabled=true;m_editSpecialBtn->m_scaleMultiplier=1.2f;
            std::function<void(CCNode*)> restore=[&](CCNode* node){if(auto rgba=typeinfo_cast<CCNodeRGBA*>(node)){rgba->setColor({255,255,255});rgba->setOpacity(255);}for(auto child:CCArrayExt<CCNode*>(node->getChildren()))restore(child);};restore(m_editSpecialBtn);
        }
    }
    void toggleEditObjectButton(){EditorUI::toggleEditObjectButton();enableParralenEditSpecial();}
    void updateButtons(){EditorUI::updateButtons();enableParralenEditSpecial();lenziptools::sync(this);}
};


