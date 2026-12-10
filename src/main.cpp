#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include "Selection.hpp"
using namespace geode::prelude;

class $modify(ParralenEditorUI, EditorUI) {
    static CCNode* findWarp(CCNode* node, CCSpriteFrame* frame) {
        if(auto sprite=typeinfo_cast<CCSprite*>(node);sprite&&sprite->isFrameDisplayed(frame))return node;
        for(auto child:CCArrayExt<CCNode*>(node->getChildren()))if(auto found=findWarp(child,frame))return found;
        return nullptr;
    }
    void addParralenButton() {
        auto frame=CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName("edit_warpBtn_001.png");
        CCNode* warp=frame?findWarp(this,frame):nullptr;
        while(warp&&!typeinfo_cast<CCMenuItem*>(warp))warp=warp->getParent();
        if(!warp){log::warn("Parallen: Warp control is not built yet");return;}
        auto parent=typeinfo_cast<CCMenu*>(warp->getParent());
        if(!parent){log::error("Parallen: Warp control has no menu parent");return;}
        if(parent->getChildByID("parralen-button"))return;
        auto size=warp->getContentSize();
        auto sprite=CCNode::create();sprite->setContentSize(size);
        auto background=NineSlice::create("GJ_button_01.png");background->setContentSize(size);background->setPosition(size/2);sprite->addChild(background);
        if(auto text=parralen::uiAssets::sprite(parralen::uiAssets::toolbar)){text->setScale(frame->getOriginalSize().width/text->getContentSize().width);text->setPosition(size/2);sprite->addChild(text);}
        auto item=CCMenuItemExt::createSpriteExtra(sprite,[this](auto){
            if(parralen::inventory(m_editorLayer).rigs.empty()){
                if(auto p=parralen::SetupWindow::create(this))p->show();
            }else if(auto p=parralen::StartWindow::create(this))p->show();
        });
        item->setID("parralen-button");item->setScale(warp->getScale());
        // SpriteExtra restores m_baseScale on release. Keep it in sync with the
        // toolbar scale so clicking never grows or shifts the button's hit area.
        item->m_baseScale=warp->getScale();
        if(auto native=typeinfo_cast<CCMenuItemSpriteExtra*>(warp)){
            item->m_scaleMultiplier=native->m_scaleMultiplier;
            item->m_animationEnabled=native->m_animationEnabled;
        }
        float step=warp->getScaledContentSize().width+3.f;
        for(auto n:CCArrayExt<CCNode*>(parent->getChildren())){
            if(std::abs(n->getPositionY()-warp->getPositionY())<1&&n!=warp){
                float distance=warp->getPositionX()-n->getPositionX();if(distance>0&&distance<step+15)step=distance;
            }
        }
        item->setPosition(warp->getPosition()+CCPoint{step,0});parent->addChild(item);
        log::info("Parallen: attached beside the actual Warp control at {}, {}",item->getPositionX(),item->getPositionY());
    }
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
    void updateButtons(){EditorUI::updateButtons();enableParralenEditSpecial();}
};

