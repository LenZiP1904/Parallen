#pragma once
#include "Editor.hpp"
#include <Geode/binding/GJEffectManager.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/binding/Slider.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/binding/SliderTouchLogic.hpp>
#include <Geode/binding/GameToolbox.hpp>
#include <Geode/cocos/misc_nodes/CCClippingNode.h>
#include <Geode/cocos/extensions/GUI/CCControlExtension/CCScale9Sprite.h>
#include <functional>
#include "AxisFont.hpp"
#include "UiAssets.hpp"
#include "ButtonIcons.hpp"
#include "PreviewMath.hpp"
#include <Geode/binding/CreateMenuItem.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/binding/ObjectToolbox.hpp>

namespace parralen {
inline CCLabelBMFont* label(CCNode* parent,std::string const& text,float x,float y,float scale=.35f,char const* font="bigFont.fnt"){
    auto l=CCLabelBMFont::create(text.c_str(),font);l->setScale(scale);l->setPosition({x,y});parent->addChild(l,2);return l;
}
inline CCMenuItemSpriteExtra* button(CCMenu* menu,std::string const& text,float x,float y,float width,std::function<void()> callback){
    auto spr=ButtonSprite::create(text.c_str(),(int)width,0,.3f,true,"bigFont.fnt","GJ_button_01.png",19);
    auto b=CCMenuItemExt::createSpriteExtra(spr,[callback](auto){callback();});b->setPosition({x,y});menu->addChild(b);return b;
}
inline CCMenuItemSpriteExtra* iconButton(CCMenu* menu,char const* frame,float x,float y,float scale,std::function<void()> callback,float rotation=0,bool flipY=false){
    auto sprite=CCSprite::createWithSpriteFrameName(frame);sprite->setScale(scale);sprite->setRotation(rotation);sprite->setFlipY(flipY);
    auto b=CCMenuItemExt::createSpriteExtra(sprite,[callback](auto){callback();});b->setPosition({x,y});menu->addChild(b);return b;
}
inline CCMenuItemSpriteExtra* blankButton(CCMenu* menu,float x,float y,std::function<void()> callback){
    auto spr=CircleButtonSprite::create(CCNode::create());spr->setScale(.57f);
    auto b=CCMenuItemExt::createSpriteExtra(spr,[callback](auto){callback();});b->setPosition({x,y});menu->addChild(b);return b;
}
inline void toggleOpacity(CCMenuItemSpriteExtra* b,bool enabled){
    if(auto spr=typeinfo_cast<CCNodeRGBA*>(b->getNormalImage()))spr->setOpacity(enabled?255:85);
}
inline void roundedShape(CCDrawNode* drawing,CCRect r,float radius,ccColor4F fill,ccColor4F border={0,0,0,0},float width=0){
    std::vector<CCPoint> points;
    CCPoint centres[4]={{r.getMaxX()-radius,r.getMaxY()-radius},{r.getMinX()+radius,r.getMaxY()-radius},{r.getMinX()+radius,r.getMinY()+radius},{r.getMaxX()-radius,r.getMinY()+radius}};
    for(int corner=0;corner<4;++corner)for(int step=0;step<=8;++step){float angle=(corner*90.f+step*90.f/8)*3.14159265f/180;points.push_back(centres[corner]+CCPoint{std::cos(angle)*radius,std::sin(angle)*radius});}
    drawing->drawPolygon(points.data(),(unsigned)points.size(),fill,width,border);
}
inline CCClippingNode* roundedClip(CCRect r,float radius){
    auto stencil=CCDrawNode::create();roundedShape(stencil,r,radius,{1,1,1,1});return CCClippingNode::create(stencil);
}
class RateWindow:public Popup{
public:
    static RateWindow* create(double rate,std::function<void(double)> changed){
        auto p=new RateWindow;if(!p->init(215,125)){delete p;return nullptr;}p->autorelease();p->setTitle("Easing Rate","goldFont.fnt",.5f);
        label(p->m_mainLayer,"Rate",57,68,.45f,"chatFont.fnt");auto input=TextInput::create(85,"Rate");input->setPosition({136,68});input->setString(number(rate));input->setCommonFilter(CommonFilter::Float);input->setFontScale(.55f);p->m_mainLayer->addChild(input);
        input->setCallback([changed](auto const&s){try{auto v=std::stod(s);if(std::isfinite(v)&&v>0&&v<=100)changed(v);}catch(...){}});
        button(p->m_buttonMenu,"OK",108,27,65,[p]{p->onClose(nullptr);});return p;
    }
};
inline void fit(Popup* popup,CCLayer* main,float w,float h){
    auto win=CCDirector::sharedDirector()->getWinSize();main->setScale(std::min({1.f,win.width*.94f/w,win.height*.94f/h}));
}
inline void syncSliderRange(Slider* slider){
    float value=std::clamp(slider->getValue(),0.f,1.f);
    float travel=slider->m_groove->getScaledContentSize().width;
    // setMaxOffset synchronizes both native lengths: the touch clamp and the
    // thumb's scaled value denominator. Do not change its visual size here.
    slider->m_touchLogic->setMaxOffset(float(previewMath::sliderMaxOffset(travel,slider->getThumb()->getScale())));
    slider->setValue(value);
}
inline void placeSlider(CCNode* parent,Slider* slider,CCPoint centre,float scale,int z=0){
    syncSliderRange(slider);
    slider->setScale(scale);parent->addChild(slider,z);
    // Slider is a CCLayer, with its own anchor and internal track offset.
    // Align the visible groove, not the layer origin; use the parent's space
    // so popup scaling and the native thumb's touch coordinates stay intact.
    auto groove=slider->m_groove;
    auto actual=parent->convertToNodeSpace(groove->convertToWorldSpace(groove->getContentSize()/2));
    slider->setPosition(slider->getPosition()+centre-actual);
    auto aligned=parent->convertToNodeSpace(groove->convertToWorldSpace(groove->getContentSize()/2));
    log::info("Parallen slider alignment: desired ({:.2f}, {:.2f}), track ({:.2f}, {:.2f})",centre.x,centre.y,aligned.x,aligned.y);
}
inline float sliderRightEdge(CCNode* parent,Slider* slider){
    auto groove=slider->m_groove;return parent->convertToNodeSpace(groove->convertToWorldSpace({groove->getContentSize().width,groove->getContentSize().height/2})).x;
}
inline Slider* sizedSlider(CCNode* target,SEL_MenuHandler handler,float length){
    auto reference=Slider::create(target,handler,.55f);
    auto slider=Slider::create(target,handler,.55f*length/(reference->m_groove->getScaledContentSize().width*.9f));
    // Track-length construction also scales native thumb graphics. Normalize
    // the visible thumb and groove to the actual compact-slider reference.
    float value=slider->getValue();
    auto a=reference->getThumb(),b=slider->getThumb();
    b->setScaleX(a->getScaleX());b->setScaleY(a->getScaleY());b->setContentSize(a->getContentSize());b->setAnchorPoint(a->getAnchorPoint());
    for(auto pair:{std::pair{a->getNormalImage(),b->getNormalImage()},std::pair{a->getSelectedImage(),b->getSelectedImage()},std::pair{a->getDisabledImage(),b->getDisabledImage()}})if(pair.first&&pair.second){pair.second->setScaleX(pair.first->getScaleX());pair.second->setScaleY(pair.first->getScaleY());pair.second->setAnchorPoint(pair.first->getAnchorPoint());pair.second->setPosition(pair.first->getPosition());}
    for(auto pair:{std::pair{reference->m_groove,slider->m_groove},std::pair{reference->m_sliderBar,slider->m_sliderBar}}){float height=pair.second->getScaledContentSize().height;if(height>0)pair.second->setScaleY(pair.second->getScaleY()*pair.first->getScaledContentSize().height/height);}
    syncSliderRange(slider);slider->setValue(value);
    return slider;
}
#include "EasingWindow.hpp"
class Surface:public CCLayer{
public:
    std::function<bool(CCPoint)> began;
    std::function<void(CCPoint)> moved;
    std::function<void()> ended;
    std::function<bool(float,CCPoint)> wheel;
    static Surface* create(){auto p=new Surface;if(p->init()){p->autorelease();p->setTouchEnabled(true);return p;}delete p;return nullptr;}
    void registerWithTouchDispatcher() override {CCTouchDispatcher::get()->addTargetedDelegate(this,-510,true);}
    bool ccTouchBegan(CCTouch*t,CCEvent*)override{return began&&began(convertToNodeSpace(t->getLocation()));}
    void ccTouchMoved(CCTouch*t,CCEvent*)override{if(moved)moved(convertToNodeSpace(t->getLocation()));}
    void ccTouchEnded(CCTouch*,CCEvent*)override{if(ended)ended();}
    void ccTouchCancelled(CCTouch*,CCEvent*)override{if(ended)ended();}
    bool scrollWheel(float y,float)override{return wheel&&wheel(y,convertToNodeSpace(getMousePos()));}
};
#include "PreviewView.hpp"
class InfoWindow:public Popup{
    static std::string wrap(std::string const& text){
        auto measure=CCLabelBMFont::create("","chatFont.fnt");measure->setScale(.5f);
        std::istringstream paragraphs(text);std::string paragraph,result;bool first=true;
        while(std::getline(paragraphs,paragraph)){
            if(!first)result+='\n';first=false;
            std::istringstream words(paragraph);std::string word,line;
            while(words>>word){auto next=line.empty()?word:line+" "+word;measure->setString(next.c_str());
                if(!line.empty()&&measure->getScaledContentSize().width>304){result+=line+"\n";line=word;}else line=next;}
            result+=line;
        }
        return result;
    }
    static void colourWords(CCLabelBMFont* label,std::string text){
        std::replace(text.begin(),text.end(),'\n',' ');std::transform(text.begin(),text.end(),text.begin(),[](unsigned char c){return char(std::tolower(c));});
        for(auto const& entry:std::vector<std::pair<std::string,ccColor3B>>{{"white:",{255,255,255}},{"green:",{80,255,80}},{"orange:",{255,153,26}},{"green outline:",{80,255,80}},{"red point:",{255,60,60}},{"purple point:",{180,80,255}},{"midpoint",{80,255,80}},{"in-between",{255,153,26}},{"preview window",{255,230,60}},{"curve window",{200,125,255}},{"list window",{80,170,255}}})
            for(size_t pos=text.find(entry.first);pos!=std::string::npos;pos=text.find(entry.first,pos+entry.first.size()))for(size_t i=pos;i<pos+entry.first.size();++i)if(auto glyph=typeinfo_cast<CCSprite*>(label->getChildByTag(int(i))))glyph->setColor(entry.second);
    }
public:
    static InfoWindow* create(std::vector<std::pair<std::string,std::string>> const& entries,bool approved=false,char const* helpTitle="Parallen Help"){
        auto p=new InfoWindow;if(!p->init(350,270,"square01_001.png")){delete p;return nullptr;}p->autorelease();p->setTitle(helpTitle);
        p->m_closeBtn->setVisible(false);p->m_closeBtn->setEnabled(false);
        auto okay=ButtonSprite::create("OK","goldFont.fnt","GJ_button_01.png",.7f);
        auto okayButton=CCMenuItemExt::createSpriteExtra(okay,[p](auto){p->onClose(nullptr);});float okayHeight=okay->m_BGSprite->getScaledContentSize().height;
        okayButton->setPosition({175,12+okayHeight/2});p->m_buttonMenu->addChild(okayButton);
        float scrollBottom=12+okayHeight+10,viewHeight=230-scrollBottom;
        auto scroll=ScrollLayer::create({320,viewHeight});scroll->setAnchorPoint({0,0});scroll->setPosition({15,scrollBottom});p->m_mainLayer->addChild(scroll);
        struct Entry{CCNode* node;float x,y;};std::vector<Entry> nodes;float height=5;
        for(auto const& [title,body]:entries){
            std::vector<ButtonIcon> icons;auto glyph=glyphForTip(title);
            if(title.find("Editor / Preview")!=std::string::npos)icons={ButtonIcon::EditorZoom,ButtonIcon::Fit};
            else if(title=="Scroll / Pause")icons={ButtonIcon::DoubleArrow,ButtonIcon::Pause};
            else if(title=="Layers Above / Below"||title=="Inserted layers")icons={ButtonIcon::AddAbove,ButtonIcon::AddBelow};
            else if(title=="Natural perspective")icons={ButtonIcon::Reset};
            else if(title=="Curve Window")icons={ButtonIcon::Expand};
            else if(glyph!=ButtonIcon::None)icons={glyph};
            if(approved){icons.clear();if(title=="Expand Window")icons={ButtonIcon::Expand};if(title=="Reset Button")icons={ButtonIcon::Reset};if(title=="Additional Settings"||title=="Generated Cog")icons={ButtonIcon::Cog};if(title=="Exit")icons={ButtonIcon::Exit};if(title=="Add Above / Add Below")icons={ButtonIcon::AddAbove,ButtonIcon::AddBelow};if(title=="Remove Cell")icons={ButtonIcon::Minus};}
            std::vector<std::string> iconValues;
            if(approved){
                if(title=="Preview Zoom / Editor Camera")icons={ButtonIcon::Fit,ButtonIcon::EditorZoom};
                if(title=="1:1 View / Gameplay View"){icons={ButtonIcon::None,ButtonIcon::Expand};iconValues={"1:1",""};}
                if(title=="Show / Hide Grid")icons={ButtonIcon::Grid};
                if(title=="Scroll Speed"){icons.assign(5,ButtonIcon::None);for(int i=0;i<5;++i)iconValues.push_back(previewMath::speedLabel(i));}
                if(title=="Scroll / Static View")icons={ButtonIcon::DoubleArrow,ButtonIcon::Pause};
                if(title=="Warp Mode")icons={ButtonIcon::Warp};if(title=="Play Animation")icons={ButtonIcon::Play};
                if(title=="Easing")icons={ButtonIcon::Cog};
                if(title=="Reset View"||title=="Reset Curve")icons={ButtonIcon::Reset};
                if(title=="Swap Expanded Windows")icons={ButtonIcon::Switch};
                if(title=="Collapse")icons={ButtonIcon::Collapse};
            }
            float x=6;
            if(title=="Built with ChatGPT")if(auto logo=uiAssets::sprite(uiAssets::chatgpt)){logo->setScale(16/logo->getContentSize().width);nodes.push_back({logo,x+8,height+7});x+=24;}
            for(size_t i=0;i<icons.size();++i){
                auto kind=icons[i];auto glyphNode=buttonGlyph(kind);
                if(i<iconValues.size()&&!iconValues[i].empty()){auto text=CCLabelBMFont::create(iconValues[i].c_str(),"bigFont.fnt");text->limitLabelWidth(33,.72f,.25f);text->setPosition({16,17.5f});glyphNode->addChild(text);}
                if(approved&&title=="1:1 View / Gameplay View"&&i==1)glyphNode->setRotation(45);
                CCNode* icon;
                // The add buttons already contain their triangular green backing.
                // All other controls use their one native circular backing.
                if(kind==ButtonIcon::AddAbove||kind==ButtonIcon::AddBelow){icon=glyphNode;icon->setScale(.5f);}
                else{icon=CircleButtonSprite::create(glyphNode);icon->setScale(.23f);}
                nodes.push_back({icon,x+8,height+7});x+=20;
                if(i+1<icons.size()){auto slash=CCLabelBMFont::create("/","bigFont.fnt");slash->setScale(.22f);nodes.push_back({slash,x+2,height+7});x+=8;}
            }
            if(approved&&(title=="Generate"||title=="Apply")){auto icon=ButtonSprite::create(title.c_str(),"goldFont.fnt","GJ_button_01.png",.7f);icon->setScale(.35f);nodes.push_back({icon,30,height+7});x=58;}
            auto heading=CCLabelBMFont::create(title.c_str(),approved?"bigFont.fnt":"goldFont.fnt");heading->setScale(.4f);heading->setAnchorPoint({0,1});heading->limitLabelWidth(310-x,.4f,.28f);nodes.push_back({heading,x,height});if(approved)colourWords(heading,title);height+=23;
            auto text=CCLabelBMFont::create(wrap(body).c_str(),"chatFont.fnt");text->setScale(.5f);text->setAlignment(kCCTextAlignmentLeft);text->setAnchorPoint({0,1});if(approved)colourWords(text,wrap(body));nodes.push_back({text,6,height});height+=text->getScaledContentSize().height+18;
        }
        bool overflow=height>viewHeight;float contentHeight=std::max(viewHeight,height);scroll->m_contentLayer->setContentSize({320,contentHeight});
        for(auto item:nodes){item.node->setPosition({item.x,contentHeight-item.y});scroll->m_contentLayer->addChild(item.node);}
        scroll->setTouchEnabled(overflow);scroll->enableScrollWheel(overflow);scroll->scrollToTop();return p;
    }
};
class ParralenSettingsWindow:public Popup{
public:
    static ParralenSettingsWindow* create(bool enabled,bool warnings,bool flip,bool snapping,bool labelGroups,std::function<void(bool)> changed,std::function<void(bool)> warningsChanged,std::function<void(bool)> flipChanged,std::function<void(bool)> snappingChanged,std::function<void(bool)> labelGroupsChanged,std::function<void()> regroup,std::function<void()> room,std::function<void()> save,std::function<void(bool)> reset){
        constexpr float gap=14,height=308;
        float buttonWidth=0;for(auto title:{"Set to Default","Apply Default","Regroup Parallax","Regroup Level","Factory Default","Coming Soon!"}){auto measure=CCLabelBMFont::create(title,"bigFont.fnt");buttonWidth=std::max(buttonWidth,std::ceil(measure->getContentSize().width*.3f+12));}
        float width=std::max(290.f,buttonWidth*2+gap+28),centre=width/2;
        auto p=new ParralenSettingsWindow;if(!p->init(width,height)){delete p;return nullptr;}p->autorelease();p->setTitle("Parallen Settings","goldFont.fnt",.45f);fit(p,p->m_mainLayer,width,height);
        p->m_closeBtn->setVisible(false);p->m_closeBtn->setEnabled(false);
        iconButton(p->m_buttonMenu,"GJ_infoIcon_001.png",18,290,1.f,[]{
            if(auto info=InfoWindow::create({
                {"Generate Test Objects","Generate an object for each layer using the selected preview shape, colours, warp and rotation. The factory shape uses a white square. Enabled in factory defaults."},
                {"Disable Warnings","Turn off the performance warning shown when generating more than 25 layers."},
                {"Flip Z Order","Reverse which generated layers appear in front."},
                {"Value Snapping","Snap sliders to increments, or zero."},
                {"Label Area Scale Triggers","Show each Area Scale trigger's Group ID as text over the trigger. Enabled in factory defaults."},
                {"Apply Default","Apply your saved default settings, or factory settings if no default has been saved."},
                {"Set to Default","Save your current Parallen settings as your default."},
                {"Factory Default","Apply Parallen's factory settings, including Generate Test Objects enabled. Your saved default is kept."},
                {"Regroup Parallax","Move this parallax's Group IDs to unused IDs and update related objects, triggers and linked edit sets. Confirmation is required."},
                {"Regroup Level","Move other level groups and update their references to make room for this parallax. Confirmation is required."}
            },true,"Parallen Settings Help"))info->show();
        });
        float checkboxLeft=centre-buttonWidth-gap/2;
        auto preference=[p,centre,checkboxLeft,width](bool value,std::function<void(bool)> changed,char const* title,float y){auto c=CCMenuItemExt::createTogglerWithStandardSprites(.6f,[changed](auto t){changed(!t->isToggled());});c->toggle(value);float boxWidth=c->getScaledContentSize().width;c->setPosition({checkboxLeft+boxWidth/2,y});p->m_buttonMenu->addChild(c);auto text=label(p->m_mainLayer,title,checkboxLeft+boxWidth+8,y,.3f);text->setAnchorPoint({0,.5f});text->limitLabelWidth(width-14-text->getPositionX(),.3f,.2f);};
        preference(enabled,changed,"Generate Test Objects",250);preference(warnings,warningsChanged,"Disable Warnings",226);preference(flip,flipChanged,"Flip Z Order",202);preference(snapping,snappingChanged,"Value Snapping",178);preference(labelGroups,labelGroupsChanged,"Label Area Scale Triggers",154);
        float left=centre-(buttonWidth+gap)/2,right=centre+(buttonWidth+gap)/2;
        auto sized=[p,buttonWidth](char const* title,float x,float y,std::function<void()> callback){
            auto sprite=ButtonSprite::create(title,int(buttonWidth),0,.3f,true,"bigFont.fnt","GJ_button_01.png",19);
            // Native ButtonSprite adds background padding beyond its nominal
            // width. Give the visible background and hit box the same bounds.
            auto size=CCSize{buttonWidth,19};
            auto bg=sprite->m_BGSprite;bg->setContentSize({size.width/std::abs(bg->getScaleX()),size.height/std::abs(bg->getScaleY())});bg->setAnchorPoint({.5f,.5f});bg->setPosition(size/2);
            sprite->setContentSize(size);sprite->m_label->setPosition(size/2);CCRect glyphBounds;bool firstGlyph=true;for(auto node:CCArrayExt<CCNode*>(sprite->m_label->getChildren()))if(node->isVisible()&&node->getContentSize().width>0&&node->getContentSize().height>0){auto box=node->boundingBox();if(firstGlyph){glyphBounds=box;firstGlyph=false;}else{float left=std::min(glyphBounds.getMinX(),box.getMinX()),bottom=std::min(glyphBounds.getMinY(),box.getMinY()),right=std::max(glyphBounds.getMaxX(),box.getMaxX()),top=std::max(glyphBounds.getMaxY(),box.getMaxY());glyphBounds={left,bottom,right-left,top-bottom};}}if(!firstGlyph){auto centre=sprite->convertToNodeSpace(sprite->m_label->convertToWorldSpace(glyphBounds.origin+glyphBounds.size/2));sprite->m_label->setPosition(sprite->m_label->getPosition()+size/2-centre);}
            auto item=CCMenuItemExt::createSpriteExtra(sprite,[callback](auto){callback();});item->setPosition({x,y});p->m_buttonMenu->addChild(item);return item;
        };
        sized("Set to Default",left,84,[save]{createQuickPopup("Save default?","Replace your saved Parallen default with these settings?","Cancel","Save",[save](auto,bool yes){if(yes)save();});});
        sized("Apply Default",left,112,[p,reset]{reset(false);p->onClose(nullptr);});
        sized("Regroup Parallax",right,112,[p,regroup]{p->onClose(nullptr);regroup();});
        sized("Regroup Level",right,84,[p,room]{p->onClose(nullptr);room();});
        sized("Factory Default",left,56,[p,reset]{reset(true);p->onClose(nullptr);});
        auto soon=sized("Coming Soon!",right,56,[]{});soon->setEnabled(false);toggleOpacity(soon,false);
        auto okay=ButtonSprite::create("OK","goldFont.fnt","GJ_button_01.png",.7f);auto close=CCMenuItemExt::createSpriteExtra(okay,[p](auto){p->onClose(nullptr);});close->setPosition({centre,23});p->m_buttonMenu->addChild(close);return p;
    }
};
class SetupWindow:public Popup{
    std::shared_ptr<PreviewState> expandedState=std::make_shared<PreviewState>();
    PreviewView* previewView=nullptr;
    std::vector<std::pair<CCNode*,bool>> compactControls;
    EditorUI* ui=nullptr;
    Config config;
    Config initialConfig;
    // Only retained while constructing the popup; ordinary edits and final generation use fresh scans.
    std::optional<Inventory> openingInventory;
    Config snappingDefaults=factoryConfig();
    void syncSnapDefaults(){snappingDefaults=factoryConfig();if(auto saved=decodeConfig(Mod::get()->getSavedValue<std::string>("user-defaults","")))snappingDefaults=*saved;PreviewState defaults(false);defaults.decode(Mod::get()->getSavedValue<std::string>("default-preview-state",snappingDefaults.previewState));expandedState->defaultPreviewZoom=defaults.previewZoom;expandedState->defaultCameraZoom=defaults.zoom;}
    bool replacing=false;
    Ref<CCArray> previous;
    std::map<GameObject*,std::string> previousState;
    bool spacingWasFocused=false;
    bool editing=false,changed=true,playing=false,generateTests=false,labelAreaGroups=true,initialLabelAreaGroups=true,setupObjectMode=false;
    bool curveExpanded=false,disableWarnings=false;
    int selectedRow=-1;
    std::set<int> conflicts;
    std::set<int> invalidRows;
    std::map<std::pair<int,bool>,std::string> invalidCells;
    bool rowWasFocused=false;
    std::vector<TextInput*> rowInputs;
    std::vector<CCNode*> rowNodes;
    std::vector<CCDrawNode*> rowHighlights;
    std::vector<CCLabelBMFont*> rowLayerLabels;
    CCNode* curveExpandedControls=nullptr;
    std::map<std::string,TextInput*> curveOverlayInputs;
    std::vector<Slider*> curveOverlaySliders;
    bool overlaySyncing=false;
    void enableCurveOverlay(bool enabled){
        for(auto [key,input]:curveOverlayInputs){bool active=enabled&&!(editing&&(key=="above"||key=="below"));if(!active&&input->isFocused())input->unfocus();input->setEnabled(active);}
        for(auto slider:curveOverlaySliders){int tag=slider->getThumb()->getTag();bool active=enabled&&!(editing&&(tag==2||tag==3));slider->m_enabled=active;slider->getThumb()->setEnabled(active);slider->m_touchLogic->setTouchEnabled(active);}
    }
    void syncCurveOverlay(){
        overlaySyncing=true;
        for(auto [key,input]:curveOverlayInputs)if(!input->isFocused()){auto text=key=="focal"?fmt::format("{:.2f}",config.focalStrength):inputs.at(key)->getString();if(key=="distance"&&error.empty())text=fmt::format("{:.1f}",config.distance);input->setString(text);}
        for(auto slider:curveOverlaySliders){float value=0;switch(slider->getThumb()->getTag()){case 2:value=float(layerCountSliderValue(config.above));break;case 3:value=float(layerCountSliderValue(config.below));break;case 4:value=float((config.distance-1)/29);break;case 5:value=float(zShiftSliderValue(config.zShift));break;}slider->setValue(std::clamp(value,0.f,1.f));}
        overlaySyncing=false;
    }

    CCNode* pointPopup=nullptr;CCLabelBMFont* pointText=nullptr;Ref<CCLabelBMFont> pointMeasure;bool moveTimeFocused=false;
    CCClippingNode* graphClipNode=nullptr;
    Slider* focalSlider=nullptr;
    std::vector<CCMenuItemSpriteExtra*> listButtons;
    int rigIndex=0,dragMode=0,easingIndex=0,rigSpawn=0;
    std::vector<double> original,values;
    float elapsed=0;
    Surface* surface=nullptr;
    CCDrawNode* drawing=nullptr;
    CCDrawNode* graphDrawing=nullptr;
    CCNode* axisLabels=nullptr;
    bool minFocused=false,maxFocused=false;
    ScrollLayer* rows=nullptr;
    CCLabelBMFont* status=nullptr;
    CCLabelBMFont* easeLabel=nullptr;
    CCMenuItemSpriteExtra* playToggle=nullptr;
    int playIconState=-1;
    CCNode* easingProbe=nullptr;
    Ref<CCActionInterval> easingAction;
    std::map<int,Slider*> sliders;
    std::map<std::string,TextInput*> inputs;
    std::map<std::string,CCLabelBMFont*> fieldLabels;
    std::string error;
    static constexpr char const* easeNames[19]={"None","Ease In Out","Ease In","Ease Out","Elastic In Out","Elastic In","Elastic Out","Bounce In Out","Bounce In","Bounce Out","Exponential In Out","Exponential In","Exponential Out","Sine In Out","Sine In","Sine Out","Back In Out","Back In","Back Out"};
    CCRect graphPanel{14,14,145,125};
    CCRect graph{20,20,133,113};
    CCRect preview{14,151,145,126};
    CCRect list{343,14,145,263};
    void showInfo(){
        bool playback=!setupObjectMode&&(editing||replacing);
        if(curveExpanded){
            std::vector<std::pair<std::string,std::string>> entries={{"Expanded Curve Window (Left)","Shows an expanded view of your parallax's scale curve. Select a point to see its layer number, Z position and scale."},{"Points","Click a point to see its layer number, Z position and scale.\n\nWhite: original layer.\nGreen: midpoint layer.\nOrange: in-between layer.\nGreen outline: point selected in the List Window.\nPurple point: midpoint not visible.\nRed point: not visible. Scale is shown without the limit for reference; the object keeps its limited scale."},{"Preview Window (Right)","Shows a small preview of your parallax. Click and drag to adjust the view."},{"Layers Above","Adjust the number of layers above the midpoint."},{"Layers Below","Adjust the number of layers below the midpoint."},{"Focal Length","Adjust perspective strength from 0.50 to 2.00. The centred value, 1.00, is the natural curve; move right for stronger perspective."},{"Z Spacing","Adjust the distance between layers along the Z axis. 30 units = 1 block."},{"Z Shift","Adjust the midpoint's Z position above or below 0, where its scale is 1. Layers above and below follow proportionally."},{"Reset Curve","Click to restore focal length, Z spacing and Z shift to your current default settings."},{"Swap Expanded Windows","Click to switch between the expanded Preview Window and expanded Curve Window."},{"Collapse","Click to collapse the Curve Window and return to the main layout."}};
            if(editing)entries.erase(entries.begin()+3,entries.begin()+5);
            if(playback)entries.insert(entries.begin()+3,{"Play Animation","Click to play the transition between the original and edited parallax. The Curve Window and Preview Window use the same easing and move time."});
            if(auto p=InfoWindow::create(entries,true,"Curve Window Help"))p->show();return;
        }
        if(previewView&&previewView->isExpanded()){
            std::vector<std::pair<std::string,std::string>> entries={{"Expanded Preview Window (Left)","Shows an expanded view of your parallax. Click and drag to adjust the view."},{"Icon Window (Right)","Set C1 (near-layer colour), C2 (far-layer colour) and the background colour to personalise your preview. Select an object to use as the preview shape. Cube replaces the cluster with one cube between the last selected layer and the next layer above. Def returns to the default shape. At the highest layer, the layer below supplies the back face."},{"Preview Zoom / Editor Camera","Click to switch between Preview Zoom, which freely scales the view for inspecting your parallax, and Editor Camera, which accurately reproduces Geometry Dash's in-game camera zoom."},{"1:1 View / Gameplay View","Switch between 1:1 View, which matches the editor's default scale, and Gameplay View, which fits the height of the gameplay screen into the Preview Window."},{"Show / Hide Grid","Click to show or hide the grid in the Preview Window."},{"Scroll Speed","Click to cycle between Geometry Dash's five player speeds: .5x, 1x, 2x, 3x and 4x."},{"Scroll / Static View","Switch between Scroll View and Static View to see a continuous scrolling preview or a single cluster of your parallax."},{"Warp Mode","Click to reshape or rotate your preview object using the handles."},{"Reset View","Click to return the view to centre. While Warp Mode is active, click to reset the object's shape and rotation."},{"Swap Expanded Windows","Click to switch between the expanded Preview Window and expanded Curve Window."},{"Collapse","Click to collapse the Preview Window and return to the main layout."}};
            if(playback)entries[7]={"Play Animation","Click to play the transition between the original and edited parallax using your easing and move time."};
            if(playback)entries[8].second="Click to return the view to centre.";
            if(auto p=InfoWindow::create(entries,true,"Preview Window Help"))p->show();return;
        }
        if(!editing){
            std::vector<std::pair<std::string,std::string>> entries={{"Preview Window (Top Left)","Shows how your parallax looks. Drag to move the preview, or expand it for more controls."},{"Curve Window (Bottom Left)","Shows the scale curve for your parallax layers. Expand it to adjust the curve and inspect individual points."},{"Expand Window","Click to expand the Preview Window or Curve Window for more controls."},{"Reset Button","Click to centre the preview view or restore the curve to your current default settings."},{"Layers Above","Adjust the number of layers above the midpoint."},{"Layers Below","Adjust the number of layers below the midpoint."},{"Z Spacing","Adjust the distance between layers along the Z axis. 30 units = 1 block."},{"Z Shift","Adjust the midpoint's Z position above or below 0, where its scale is 1. Layers above and below follow proportionally."},{"GID Start","Set the Group ID for the first (farthest) layer. Group IDs count upwards as more layers are added."},{"GID Spawn","Set the Group ID used by the Spawn trigger to activate the parallax."},{"Additional Settings","Click to access additional settings."},{"Generate","Generate the parallax using your current settings."},{"Exit","Exit Parallen."},{"List Window (Far Right)","Shows each layer's number, scale and Group ID. Select a row to highlight its point on the curve, or manually edit its scale or Group ID."},{"Add Above / Add Below","Select a row in the List Window, then add an in-between layer above or below it. In-between layers are shown in orange."},{"Remove Cell","Click to remove the selected cell. The values of surrounding layers will not be adjusted."}};
            entries.insert(entries.begin()+2,{"Points","White: original layer.\nGreen: midpoint layer.\nOrange: in-between layer.\nGreen outline: point selected in the List Window.\nPurple point: midpoint not visible.\nRed point: not visible. Scale is shown without the limit for reference; the object keeps its limited scale."});
            if(replacing)for(auto& entry:entries)if(entry.first=="Generate")entry={"Apply","Apply your current settings to this parallax."};
            if(playback)entries.insert(entries.begin()+4,{"Play Animation","Click to preview the transition between the original and edited parallax."});
            if(auto p=InfoWindow::create(entries,true,"New Parallax Help"))p->show();return;
        }
        std::vector<std::pair<std::string,std::string>> entries={{"Preview Window (Top Left)","Shows how your edited parallax looks. Click and drag to adjust the view."},{"Curve Window (Bottom Left)","Shows the scale curve for your edited parallax. During playback, the Curve Window and Preview Window use the same easing and move time. Expand the Curve Window to inspect individual points."},{"Expand Window","Click to expand the Preview Window or Curve Window for more controls."},{"Reset Button","Click to centre the preview view or restore the curve to your current default settings."},{"Z Spacing","Adjust the distance between layers along the Z axis. 30 units = 1 block."},{"Z Shift","Adjust the midpoint's Z position above or below 0, where its scale is 1. Layers above and below follow proportionally."},{"GID Spawn","Set the Group ID used by the Spawn trigger to activate this edited parallax."},{"Easing","Use the arrows to choose how the transition moves. Click the cog to open the easing menu."},{"Move Time","Set how long the transition takes, in seconds, using the value box or slider."},{"Additional Settings","Click to access additional settings."},{"Generate","Generate an Edit Area Scale set using your current settings."},{"Exit","Exit Parallen."},{"List Window (Far Right)","Shows each layer's number, scale and Group ID. Select a row to highlight its point on the curve, or manually edit its scale. Group IDs are read-only in Edit mode."}};
        entries.insert(entries.begin()+2,{"Points","White: original layer.\nGreen: midpoint layer.\nOrange: in-between layer.\nGreen outline: point selected in the List Window.\nPurple point: midpoint not visible.\nRed point: not visible. Scale is shown without the limit for reference; the object keeps its limited scale."});
        if(playback)entries.insert(entries.begin()+4,{"Play Animation","Click to play the transition between the original and edited parallax using your easing and move time."});
        if(replacing)for(auto& entry:entries)if(entry.first=="Generate")entry={"Apply","Apply your current settings to this Edit Area Scale set."};
        if(auto p=InfoWindow::create(entries,true,"Edit Parallax Help"))p->show();
    }

    void resetCurve(){
        Config defaults=factoryConfig();if(auto saved=decodeConfig(Mod::get()->getSavedValue<std::string>("user-defaults","")))defaults=*saved;
        defocusRows();restoreCurveDefaults(config,defaults);
        if(inputs.contains("distance"))inputs.at("distance")->setString(fmt::format("{:.1f}",config.distance));
        if(inputs.contains("zshift"))inputs.at("zshift")->setString(number(config.zShift));
        if(sliders.contains(4))sliders.at(4)->setValue(float((config.distance-1)/29));
        if(sliders.contains(5))sliders.at(5)->setValue(float(zShiftSliderValue(config.zShift)));
        for(auto it=invalidCells.begin();it!=invalidCells.end();)if(!it->first.second)it=invalidCells.erase(it);else ++it;
        invalidRows.clear();for(auto const& entry:invalidCells)invalidRows.insert(entry.first.first);
        changed=true;playing=false;elapsed=0;error.clear();refresh();syncCurveOverlay();
    }
    void openSettings(){
        dragMode=0;
        auto save=[this]{try{validate(config);config.previewState=expandedState->encode();config.flipZ=expandedState->flipZ;Mod::get()->setSavedValue("user-defaults",encodeConfig(config));Mod::get()->setSavedValue("default-disable-warnings",disableWarnings);Mod::get()->setSavedValue("default-flip-z-order",config.flipZ);Mod::get()->setSavedValue("default-generate-tests",generateTests);Mod::get()->setSavedValue("default-label-area-groups",labelAreaGroups);Mod::get()->setSavedValue("default-preview-state",config.previewState);Mod::get()->setSavedValue("default-value-snapping",expandedState->valueSnapping);syncSnapDefaults();}catch(std::exception const&e){FLAlertLayer::create("Cannot save defaults",e.what(),"OK")->show();}};
        auto reset=[this](bool factory){Config next=factoryConfig();if(!factory)if(auto c=decodeConfig(Mod::get()->getSavedValue<std::string>("user-defaults","")))next=*c;
            next.focal=std::clamp(next.focal,minimumFocal,1.);next.distance=std::clamp(next.distance,1.,30.);if(next.above<1||next.below<1){next.above=std::max(1,next.above);next.below=std::max(1,next.below);next.layers=next.above+next.below+1;next.ids.clear();}
            initializeRows(next);next.focal=std::max(next.focal,safeFocalMinimum(next));
            defocusRows();if(editing){config.focal=next.focal;config.focalStrength=next.focalStrength;config.bend=next.bend;config.distance=next.distance;config.zShift=next.zShift;config.focalReference=next.focalReference;config.overrides.assign(config.layers,0);config.manualScales.assign(config.layers,false);}else{int spawn=config.spawn,start=config.start;config=next;config.spawn=spawn;initializeRows(config);if(replacing)shiftStart(config,start);}
            disableWarnings=!factory&&Mod::get()->getSavedValue<bool>("default-disable-warnings",false);
            generateTests=factory||Mod::get()->getSavedValue<bool>("default-generate-tests",true);
            labelAreaGroups=factory||Mod::get()->getSavedValue<bool>("default-label-area-groups",true);initialLabelAreaGroups=labelAreaGroups;
            config.flipZ=!factory&&Mod::get()->getSavedValue<bool>("default-flip-z-order",next.flipZ);
            *expandedState=PreviewState(false);if(!factory)expandedState->decode(Mod::get()->getSavedValue<std::string>("default-preview-state",next.previewState));expandedState->flipZ=config.flipZ;expandedState->valueSnapping=factory||Mod::get()->getSavedValue<bool>("default-value-snapping",true);syncSnapDefaults();previewView->refreshControls();
            for(auto [key,value]:std::vector<std::pair<std::string,std::string>>{{"above",std::to_string(config.above)},{"below",std::to_string(config.below)},{"distance",fmt::format("{:.1f}",config.distance)},{"zshift",number(config.zShift)},{"layers",std::to_string(config.layers)},{"start",std::to_string(config.start)}})if(inputs.contains(key))inputs.at(key)->setString(value);
            if(sliders.contains(4))sliders.at(4)->setValue(std::clamp(float((config.distance-1)/29),0.f,1.f));if(sliders.contains(5))sliders.at(5)->setValue(float(zShiftSliderValue(config.zShift)));sliders.at(2)->setValue(std::clamp(float(layerCountSliderValue(config.above)),0.f,1.f));sliders.at(3)->setValue(std::clamp(float(layerCountSliderValue(config.below)),0.f,1.f));focalSlider->setValue(float(focalStrengthSliderValue(config.focalStrength)));changed=true;playing=false;selectedRow=-1;invalidRows.clear();invalidCells.clear();error.clear();refresh();};
        if(auto p=ParralenSettingsWindow::create(generateTests,disableWarnings,expandedState->flipZ,expandedState->valueSnapping,labelAreaGroups,[this](bool value){generateTests=value;},[this](bool value){disableWarnings=value;},[this](bool value){config.flipZ=value;expandedState->flipZ=value;},[this](bool value){expandedState->valueSnapping=value;},[this](bool value){labelAreaGroups=value;changed=true;},[this]{regroupParallax();},[this]{makeRoom();},save,reset))p->show();
    }
    void regroupParallax(){
        try{
            defocusRows();if(!invalidRows.empty())throw std::runtime_error("Resolve invalid row values before regrouping.");
            auto inv=inventory(ui->m_editorLayer);bool existing=editing||replacing;std::vector<Config> related;int parent=-1;
            if(existing){for(int j=0;j<int(inv.rigs.size());++j){Layout candidate(inv.rigs[j].config);for(int i=0;i<inv.rigs[j].config.layers;++i)if(candidate.layer(i)==Layout(initialConfig).layer(0)){parent=j;break;}if(parent>=0)break;}if(parent<0)throw std::runtime_error("The original parallax is no longer available. Reopen Parallen.");related.push_back(inv.rigs[parent].config);for(auto const& edit:inv.edits)if(edit.parentIndex==parent)related.push_back(edit.config);}
            else related.push_back(config);
            auto mapping=parallaxRegroupPlan(related,inv.used);int parentSpawn=existing?mapping.at(inv.rigs[parent].spawn):0;
            createQuickPopup("Regroup parallax?",existing?fmt::format("Move {} parallax groups to unused IDs and update related objects, triggers and edit sets? Native Undo twice restores the previous level objects.",mapping.size()):"Assign unused Group IDs to this parallax? Existing level objects will stay as they are.","Cancel","Regroup",[this,mapping,existing,parentSpawn](auto,bool yes){if(!yes)return;try{
                auto next=remapConfigGroups(config,mapping),initial=remapConfigGroups(initialConfig,mapping);validate(next);
                if(existing){for(auto const& [object,saved]:previousState)if(!ui->m_editorLayer->m_objects->containsObject(object)||object->getSaveString(ui->m_editorLayer)!=saved)throw std::runtime_error("This parallax changed. Reopen Parallen before regrouping.");regroupLevel(ui,mapping);}
                config=next;initialConfig=initial;rigSpawn=initialConfig.spawn;if(existing){auto updated=inventory(ui->m_editorLayer);for(int j=0;j<int(updated.rigs.size());++j)if(updated.rigs[j].spawn==parentSpawn){rigIndex=j;break;}}
                if(replacing){previous=CCArray::create();previousState.clear();for(auto object:CCArrayExt<GameObject*>(ui->m_editorLayer->m_objects)){auto saved=object->getSaveString(ui->m_editorLayer);auto data=parse(saved);if(editing?belongsToEditSet(data,initialConfig):belongsToBaseRig(data,initialConfig)){previous->addObject(object);previousState[object]=saved;}}}
                for(auto const& [key,value]:std::vector<std::pair<std::string,int>>{{"start",config.start},{"spawn",config.spawn}})if(inputs.contains(key))inputs.at(key)->setString(std::to_string(value));
                invalidCells.clear();invalidRows.clear();error.clear();reserveHelpers();refresh();
                FLAlertLayer::create("Parallax regrouped","The parallax now uses unused Group IDs. Related object and trigger references were updated.","OK")->show();
            }catch(std::exception const& e){FLAlertLayer::create("Cannot regroup parallax",e.what(),"OK")->show();}});
        }catch(std::exception const& e){FLAlertLayer::create("Cannot regroup parallax",e.what(),"OK")->show();}
    }
    void makeRoom(){
        try{
            std::set<int> reserved;for(int i=0;i<config.layers;++i)if(!reserved.insert(Layout(config).layer(i)).second)throw std::runtime_error("Resolve duplicate IDs within this parallax first.");
            Layout layout(config);for(int id=layout.firstPoint;id<=layout.camera;++id)reserved.insert(id);reserved.insert(config.spawn);
            auto inv=inventory(ui->m_editorLayer,replacing?previous.data():nullptr);std::set<int> keep;
            if(replacing||editing){Layout old(initialConfig);for(int i=0;i<initialConfig.layers;++i)keep.insert(old.layer(i));for(int id=old.firstPoint;id<=old.camera;++id)keep.insert(id);keep.insert(initialConfig.spawn);}
            std::vector<std::pair<int,int>> blocks;for(auto const& rig:inv.rigs){Layout old(rig.config);blocks.emplace_back(old.firstPoint,old.camera);}
            auto mapping=regroupPlan(inv.used,reserved,keep,blocks);
            if(mapping.empty()){FLAlertLayer::create("Room available","No existing groups need to be moved for this parallax.","OK")->show();return;}
            createQuickPopup("Make room?",fmt::format("Move {} existing level groups to unused IDs and update their objects and trigger references? Native Undo twice restores the previous objects.",mapping.size()),"Cancel","Regroup",[this,mapping](auto,bool yes){if(!yes)return;try{regroupLevel(ui,mapping);
                if(replacing){previous=CCArray::create();previousState.clear();for(auto object:CCArrayExt<GameObject*>(ui->m_editorLayer->m_objects)){auto saved=object->getSaveString(ui->m_editorLayer);auto data=parse(saved);if(editing?belongsToEditSet(data,initialConfig):belongsToBaseRig(data,initialConfig)){previous->addObject(object);previousState[object]=saved;}}}
                refresh();FLAlertLayer::create("Groups moved","The conflicting level groups were relocated. Your Parallen settings were kept.","OK")->show();
            }catch(std::exception const&e){FLAlertLayer::create("Cannot regroup",e.what(),"OK")->show();}});
        }catch(std::exception const&e){FLAlertLayer::create("Cannot make room",e.what(),"OK")->show();}
    }
    bool listFocused()const{for(auto input:rowInputs)if(input->isFocused())return true;return false;}
    void reserveHelpers(Config& candidate,Inventory const* cached=nullptr){
        if(candidate.ids.empty())return;
        std::optional<Inventory> fresh;if(!cached){fresh=inventory(ui->m_editorLayer,replacing?previous.data():nullptr);cached=&*fresh;}
        auto const& inv=*cached;std::set<int> reserved(candidate.ids.begin(),candidate.ids.end());reserved.insert(candidate.spawn);
        int count=(candidate.layers+8)/9+3;
        auto free=[&](int first){if(first<1||first+count-1>maxGroup)return false;for(int id=first;id<first+count;++id)if(reserved.contains(id)||inv.used.contains(id))return false;return true;};
        if(candidate.helperStart&&free(candidate.helperStart))return;
        for(int id=std::max(1,candidate.start+candidate.above+candidate.below+1);id+count-1<=maxGroup;++id)if(free(id)){candidate.helperStart=id;return;}
        for(int id=1;id+count-1<=maxGroup;++id)if(free(id)){candidate.helperStart=id;return;}
        throw std::runtime_error("No room remains for the helper groups.");
    }
    void reserveHelpers(){reserveHelpers(config,openingInventory?&*openingInventory:nullptr);}
    void checkConflicts(Inventory const* cached=nullptr){
        std::optional<Inventory> fresh;if(!cached){fresh=inventory(ui->m_editorLayer,replacing?previous.data():nullptr);cached=&*fresh;}
        conflicts=invalidRows;auto const& inv=*cached;std::map<int,int> count;
        for(int id:config.ids)++count[id];
        std::set<int> existing;
        if(editing||replacing)for(int i=0;i<initialConfig.layers;++i)existing.insert(Layout(initialConfig).layer(i));
        for(int i=0;i<config.layers;++i){int id=Layout(config).layer(i);if(id<1||id>maxGroup||count[id]>1||id==config.spawn||(inv.used.contains(id)&&!existing.contains(id)))conflicts.insert(i);}
    }
    void editRow(int index,bool group,std::string const& s){
        if(editing&&group)return;
        if(index<0||index>=config.layers)return;
        selectedRow=index;
        try{size_t end;double value=std::stod(s,&end);if(end!=s.size()||!std::isfinite(value)||value<=0)throw std::runtime_error("Enter a positive number.");
            if(group){if(value!=std::floor(value)||value>maxGroup)throw std::runtime_error("Group IDs must be whole numbers from 1-9999.");config.ids[index]=(int)value;config.manualIDs[index]=true;}
            else{if(value>1000000)throw std::runtime_error("Scale is too large.");config.overrides[index]=value;config.manualScales[index]=true;}
            invalidCells.erase({index,group});invalidRows.clear();for(auto const& [cell,draft]:invalidCells)invalidRows.insert(cell.first);changed=true;playing=false;error.clear();refresh(true);
        }catch(std::exception const& e){invalidCells[{index,group}]=s;invalidRows.insert(index);conflicts.insert(index);error=e.what();if(status)status->setString(error.c_str());}
    }
    void defocusRows(){for(auto input:rowInputs)if(input->isFocused())input->unfocus();}
    void addRow(bool above){
        if(editing)return;
        if(!invalidRows.empty()){FLAlertLayer::create("Check row values","Resolve the invalid row values before inserting layers.","OK")->show();return;}defocusRows();
        try{int interval=(selectedRow<0?std::min(config.below,config.layers-1):selectedRow)-(above?1:0);if(interval<0||interval>=config.layers-1)throw std::runtime_error("Choose a row with a neighbouring layer on that side.");insertLayer(config,interval);inputs.at("above")->setString(std::to_string(config.above));inputs.at("below")->setString(std::to_string(config.below));selectedRow=interval+1;changed=true;reserveHelpers();refresh();}catch(std::exception const&e){FLAlertLayer::create("Cannot insert layer",e.what(),"OK")->show();}
    }
    void removeRow(){
        if(editing||selectedRow<0||selectedRow>=config.layers||config.layers<=1)return;
        if(!invalidRows.empty()){FLAlertLayer::create("Check row values","Resolve the invalid row values before removing layers.","OK")->show();return;}defocusRows();
        if(!config.inserted[selectedRow]&&std::abs(config.positions[selectedRow])<1e-8){FLAlertLayer::create("Centre layer","Keep the midpoint reference layer. Its scale can still be edited in the list.","OK")->show();return;}
        if(!config.inserted[selectedRow]&&((config.positions[selectedRow]>0&&config.above<=1)||(config.positions[selectedRow]<0&&config.below<=1))){FLAlertLayer::create("Minimum layers","Keep at least one layer above and one below.","OK")->show();return;}
        if(!config.inserted[selectedRow]){if(config.positions[selectedRow]>0)--config.above;else --config.below;inputs.at("above")->setString(std::to_string(config.above));inputs.at("below")->setString(std::to_string(config.below));}
        int i=selectedRow;config.ids.erase(config.ids.begin()+i);config.positions.erase(config.positions.begin()+i);config.overrides.erase(config.overrides.begin()+i);config.manualIDs.erase(config.manualIDs.begin()+i);config.manualScales.erase(config.manualScales.begin()+i);config.inserted.erase(config.inserted.begin()+i);--config.layers;selectedRow=-1;changed=true;invalidRows.clear();refresh();
    }
    void field(std::string key,std::string title,std::string value,float x,float y,float width,bool enabled=true){
        if(!title.empty()){
            auto l=label(m_mainLayer,title,x-65,y,.28f);
            l->limitLabelWidth(65,.28f,.18f);
            fieldLabels[key]=l;
        }
        auto input=TextInput::create(width/.7f,"", "bigFont.fnt");input->setScale(.7f);input->setFontScale(.5f);input->setPosition({x,y});input->setCommonFilter(CommonFilter::Float);
        if(!title.empty())input->setID("parralen-tip:"+title);
        input->setMaxCharCount(12);input->setString(value);input->setEnabled(enabled);m_mainLayer->addChild(input);inputs[key]=input;
        input->setCallback([this,key](auto const&s){readFields();});
    }
    void addSlider(int tag,float x,float y,float value){
        auto slider=Slider::create(this,menu_selector(SetupWindow::onSlider),.55f);slider->setValue(std::clamp(value,0.f,1.f));slider->getThumb()->setTag(tag);slider->setLiveDragging(true);placeSlider(m_mainLayer,slider,{x,y},.9f,8);sliders[tag]=slider;
    }
    void onSlider(CCObject* sender){
        auto thumb=static_cast<SliderThumb*>(sender);auto v=std::clamp(thumb->getValue(),0.f,1.f);std::string key,value;auto snap=[this](double v,double step,double low,double high,double fallback){return expandedState->valueSnapping?snappedValue(v,step,low,high,fallback):v;};
        switch(thumb->getTag()){
            case 10:config.focalStrength=snap(focalStrengthFromSlider(v),.1,.5,2,snappingDefaults.focalStrength);for(int i=0;i<config.layers;++i)if(!config.inserted[i]&&!config.manualScales[i])config.overrides[i]=0;changed=true;playing=false;refresh();return;
            
            case 4:key="distance";value=fmt::format("{:.1f}",snap(zSpacingValue(v),1,1,30,snappingDefaults.distance));break;
            case 5:key="zshift";value=number(snap(zShiftValue(v),30,minimumZShift,maximumZShift,snappingDefaults.zShift));break;
            case 1:key="layers";value=std::to_string(3+(int)std::round(v*247));break;
            case 2:key=config.perspective?"above":"min";value=config.perspective?std::to_string(layerCountFromSlider(v)):fmt::format("{:.3f}",.01+v*.99);break;
            case 3:key=config.perspective?"below":"max";value=config.perspective?std::to_string(layerCountFromSlider(v)):fmt::format("{:.3f}",std::pow(100.,v));break;
            default:key="fade";value=fmt::format("{:.2f}",snap(v*5,.1,0,5,snappingDefaults.fade));if(sliders.contains(6))sliders.at(6)->setValue(float(std::stod(value)/5));break;
        }
        inputs.at(key)->setString(value);readFields();
    }
    void play(){
        playing=true;elapsed=0;easingProbe->setPosition({0,0});
        easingAction=GameToolbox::getEasedAction(CCMoveTo::create(1,{1,0}),config.easing,(float)config.rate);easingAction->startWithTarget(easingProbe);
        easingAction->update(0);
    }
    void readFields(){
        try{
            auto read=[this](char const*k){auto s=inputs.at(k)->getString();size_t pos=0;double d=std::stod(s,&pos);if(pos!=s.size()||!std::isfinite(d))throw std::runtime_error("Enter valid numeric values.");return d;};
            auto readInt=[&](char const*k){double n=read(k);if(n!=std::floor(n)||n<1||n>9999)throw std::runtime_error("Layer and group values must be whole numbers from 1-9999.");return (int)n;};
            Config next=config;next.spawn=readInt("spawn");bool resized=false;int nextCubeLayer=expandedState->cubeLayer;
            int start=readInt("start");if(start!=next.start)shiftStart(next,start);
            if(config.perspective){
                double a=read("above"),b=read("below");if(a<0||b<0||(!editing&&(a<1||b<1))||a+b>8980||a!=std::floor(a)||b!=std::floor(b))throw std::runtime_error("Layers Above and Below must each be at least 1.");int above=(int)a,below=(int)b;
                if(above!=config.above||below!=config.below){defocusRows();double selectedDepth=expandedState->cubeLayer>=0&&expandedState->cubeLayer<config.layers?config.positions[expandedState->cubeLayer]:0;resizeLayerCounts(next,above,below,inventory(ui->m_editorLayer,replacing?previous.data():nullptr).used);nextCubeLayer=-1;for(int i=0;i<next.layers;++i)if(std::abs(next.positions[i]-selectedDepth)<1e-8){nextCubeLayer=i;break;}resized=true;}
                next.distance=std::round(read("distance")*10)/10;next.zShift=read("zshift");
                if(next.distance<1||next.distance>30)throw std::runtime_error("Z Spacing must be 1.0 to 30.0.");
                if(next.zShift<minimumZShift||next.zShift>maximumZShift)throw std::runtime_error("Z Shift must be -600 to 300.");
                if(next.distance!=config.distance||next.zShift!=config.zShift)for(int i=0;i<next.layers;++i)if(!next.inserted[i]&&!next.manualScales[i])next.overrides[i]=0;
            }else next.layers=readInt("layers");
            // Display rounding must not change saved rig precision when another
            // field is edited. Read scales only when their displayed text changes.
            if(!config.perspective&&inputs.at("min")->getString()!=fmt::format("{:.3f}",config.minimum))next.minimum=read("min");
            if(!config.perspective&&inputs.at("max")->getString()!=fmt::format("{:.3f}",config.maximum))next.maximum=read("max");
            if(editing)next.fade=read("fade");
            reserveHelpers(next);validate(next);config=std::move(next);changed=true;
            if(resized){expandedState->cubeLayer=nextCubeLayer;selectedRow=-1;invalidRows.clear();invalidCells.clear();}
            if(config.perspective){if(sliders.contains(4))sliders.at(4)->setValue(std::clamp(float((config.distance-1)/29),0.f,1.f));if(sliders.contains(5))sliders.at(5)->setValue(float(zShiftSliderValue(config.zShift)));sliders.at(2)->setValue(std::clamp(float(layerCountSliderValue(config.above)),0.f,1.f));sliders.at(3)->setValue(std::clamp(float(layerCountSliderValue(config.below)),0.f,1.f));}
            error.clear();playing=false;refresh();
        }catch(std::exception const&e){error=e.what();if(status)status->setString(error.c_str());}
    }
    void refresh(bool preserveInputs=false){
        if(focalSlider)focalSlider->setValue(float(focalStrengthSliderValue(config.focalStrength)));
        error.clear();
        // Both checks need the same occupied groups: use one inventory, not two.
        std::optional<Inventory> fresh;auto const* cached=openingInventory?&*openingInventory:nullptr;
        if(!cached){fresh=inventory(ui->m_editorLayer,replacing?previous.data():nullptr);cached=&*fresh;}
        try{reserveHelpers(config,cached);}catch(std::exception const&e){error=e.what();}
        checkConflicts(cached);
        // Duplicate IDs are displayed and fixed in the table, rather than
        // preventing the rest of the editor from drawing.
        Config display=config;display.ids.clear();display.helperStart=0;display.start=1;display.spawn=9999;
        try{values=(!changed&&!original.empty())?original:scales(display);config.minimum=*std::min_element(values.begin(),values.end());config.maximum=*std::max_element(values.begin(),values.end());}catch(std::exception const&e){error=e.what();if(status)status->setString(error.c_str());return;}
        if(axisLabels){
            axisLabels->removeAllChildren();
            if(curveExpanded)for(int tick=0;tick<=8;++tick){
                float fraction=tick/8.f;auto text=fmt::format("{:.1f}",config.minimum+(config.maximum-config.minimum)*fraction);
                auto y=label(axisLabels,text,(graphPanel.getMinX()+graph.getMinX())/2,graph.origin.y+graph.size.height*fraction,.17f);y->setColor({148,78,39});axisFontFillOnly(y);y->setRotation(-90);
                auto depth=fmt::format("{:.1f}",layerDepth(config,std::lerp(config.positions.front(),config.positions.back(),double(fraction))));
                auto x=label(axisLabels,depth,graph.origin.x+graph.size.width*fraction,(graphPanel.getMinY()+graph.getMinY())/2,.17f);x->setColor({148,78,39});axisFontFillOnly(x);
            }
            if(curveExpanded){
                auto zTitle=label(axisLabels,"Z Position",graph.getMidX(),(graph.getMaxY()+graphPanel.getMaxY())/2,.23f);zTitle->setColor({148,78,39});axisFontFillOnly(zTitle);
                auto scaleTitle=label(axisLabels,"Scale",(graph.getMaxX()+graphPanel.getMaxX())/2,graph.getMidY(),.23f);scaleTitle->limitLabelWidth(22,.23f,.1f);scaleTitle->setColor({148,78,39});axisFontFillOnly(scaleTitle);
            }
        }
        if(!rows||listFocused())return;
        // A TextInput callback must not destroy its own input/listener. Reuse
        // existing rows while typing; normal rebuilds still happen after blur.
        if(preserveInputs){
            for(size_t i=0;i<values.size()&&i*2+1<rowInputs.size();++i){
                if(!rowInputs[i*2]->isFocused()&&!invalidCells.contains({int(i),false}))rowInputs[i*2]->setString(fmt::format("{:.4f}",values[i]));
                if(!rowInputs[i*2+1]->isFocused()&&!invalidCells.contains({int(i),true}))rowInputs[i*2+1]->setString(std::to_string(Layout(config).layer(int(i))));
            }
            if(status)status->setString(error.empty()?(conflicts.empty()?"":"Resolve the red Group ID rows"):error.c_str());
            return;
        }
        rowInputs.clear();rowNodes.clear();rowHighlights.clear();rowLayerLabels.clear();
        float offset=rows->getScrollFromTop();auto content=rows->m_contentLayer;content->removeAllChildren();
        float width=list.size.width-2,height=std::max(list.size.height-24,config.layers*24.f);content->setContentSize({width,height});
        int greenRow=midpointIndex(config);
        for(int i=0;i<config.layers;++i){
            // GenericContentLayer culls direct children using their bounds.
            // A zero-sized DrawNode is hidden even if its vertices are onscreen.
            auto row=CCNode::create();row->setContentSize({width,24});row->setPosition({0,height-(i+1)*24.f});content->addChild(row);
            rowNodes.push_back(row);
            auto bg=CCDrawNode::create();
            CCPoint strip[4]={{0,0},{width,0},{width,24},{0,24}};
            bg->drawPolygon(strip,4,i%2?ccColor4F{181/255.f,103/255.f,55/255.f,1}:ccColor4F{161/255.f,88/255.f,44/255.f,1},0,{0,0,0,0});
            constexpr float innerBottom=3.f,innerTop=22.5f;
            constexpr float textCentre=(innerBottom+innerTop)/2;
            roundedShape(bg,{3,innerBottom,width-6,innerTop-innerBottom},4,i%2?ccColor4F{165/255.f,89/255.f,47/255.f,1}:ccColor4F{148/255.f,78/255.f,39/255.f,1});
            if(i+1<config.layers)bg->drawSegment({0,0},{width,0},.15f,{0,0,0,.85f});row->addChild(bg);
            auto highlight=CCDrawNode::create();row->addChild(highlight,1);rowHighlights.push_back(highlight);
            auto zText=label(row,layerLabel(config,i),19,textCentre,.21f);zText->limitLabelWidth(29,.21f,.13f);
            rowLayerLabels.push_back(zText);
            auto entry=[&](float x,float width,std::string text,bool group){auto input=TextInput::create(width/.65f,"");input->setScale(.65f);input->setPosition({x,textCentre});input->getBGSprite()->setScaleY(input->getBGSprite()->getScaleY()*.78f);if(invalidCells.contains({i,group}))text=invalidCells.at({i,group});input->setString(text);input->setCommonFilter(group?CommonFilter::Uint:CommonFilter::Float);input->setFontScale(.34f);input->setCallback([this,i,group](std::string const&s){editRow(i,group,s);});row->addChild(input,3);rowInputs.push_back(input);return input;};
            auto scaleBox=entry(65,43,fmt::format("{:.4f}",values[i]),false);auto gidBox=entry(116,31,std::to_string(Layout(config).layer(i)),true);if(editing){gidBox->setEnabled(false);gidBox->getBGSprite()->setVisible(false);}
            if(i==greenRow){zText->setColor({102,255,51});scaleBox->setTextColor({102,255,51,255});gidBox->setTextColor({102,255,51,255});}
        }
        rows->scrollToFromTop(offset);
        if(status)status->setString(error.empty()?(conflicts.empty()?"":"Resolve the red Group ID rows"):error.c_str());
    }
    void drag(CCPoint p){
        if(dragMode==1&&!values.empty()){double fraction=std::clamp(double((p.x-graph.origin.x)/graph.size.width),0.,1.);double position=std::lerp(config.positions.front(),config.positions.back(),fraction);selectedRow=0;for(int i=1;i<config.layers;++i)if(std::abs(config.positions[i]-position)<std::abs(config.positions[selectedRow]-position))selectedRow=i;}
    }
    void curveLayout(bool expanded){
        if(expanded){previewLayout(true,false);curveExpanded=true;previewView->setSidebar(true);surface->setVisible(true);surface->setTouchEnabled(true);axisLabels->setVisible(true);graphPanel={14,65,312,212};graph={30,81,270,180};}
        else{curveExpanded=false;graphPanel={14,14,145,125};graph={20,20,133,113};previewView->setSidebar(false);previewLayout(false);}
        auto stencil=CCDrawNode::create();roundedShape(stencil,graphPanel,7,{1,1,1,1});graphClipNode->setStencil(stencil);
        curveExpandedControls->setVisible(expanded);enableCurveOverlay(expanded);refresh();
        for(auto slider:{focalSlider})if(slider){slider->m_enabled=expanded;slider->getThumb()->setEnabled(expanded);slider->m_touchLogic->setTouchEnabled(expanded);}
    }
    void previewLayout(bool expanded,bool palette=true){
        enableCurveOverlay(false);
        if(curveExpanded){curveExpanded=false;graphPanel={14,14,145,125};graph={20,20,133,113};auto stencil=CCDrawNode::create();roundedShape(stencil,graphPanel,7,{1,1,1,1});graphClipNode->setStencil(stencil);if(curveExpandedControls)curveExpandedControls->setVisible(false);previewView->setSidebar(false);}
        dragMode=0;
        for(auto [node,visible]:compactControls)node->setVisible(!expanded&&visible);
        surface->setTouchEnabled(!expanded);rows->setTouchEnabled(!expanded);rows->enableScrollWheel(!expanded);
        for(auto [key,input]:inputs){if(expanded&&input->isFocused())input->unfocus();
            input->setEnabled(!expanded&&!(editing&&(key=="layers"||key=="start"||key=="above"||key=="below")));}
        for(auto [tag,slider]:sliders){bool enabled=!expanded&&slider->isVisible()&&(!editing||tag==4||tag==5||tag==6);slider->m_enabled=enabled;slider->getThumb()->setEnabled(enabled);slider->m_touchLogic->setTouchEnabled(enabled);}
        previewView->setExpanded(expanded,palette);
        if(focalSlider)for(auto slider:{focalSlider}){slider->m_enabled=false;slider->getThumb()->setEnabled(false);slider->m_touchLogic->setTouchEnabled(false);}
    }
    void generate(bool accepted=false){
        checkConflicts();if(!conflicts.empty()){FLAlertLayer::create("Group ID conflicts","Resolve the red rows before generating. Regroup Level is available in settings.","OK")->show();return;}
        if(!error.empty()){FLAlertLayer::create("Check settings",error,"OK")->show();return;}
        if(config.layers>25&&!accepted&&!disableWarnings){createQuickPopup("Many layers",fmt::format("Generating {} layers may cause performance problems.",config.layers),"Cancel","Generate Anyway",[this](auto,bool yes){if(yes)generate(true);});return;}
        try{
            config.previewState=expandedState->encode();config.flipZ=expandedState->flipZ;
            validate(config);auto inv=inventory(ui->m_editorLayer);Layout layout(config);
            if(replacing){
                for(auto const& [object,saved]:previousState)if(!ui->m_editorLayer->m_objects->containsObject(object)||object->getSaveString(ui->m_editorLayer)!=saved)throw std::runtime_error("This parallax changed while the window was open. Close and reopen it before applying.");
                if(!changed&&!generateTests&&labelAreaGroups==initialLabelAreaGroups&&config.previewState==initialConfig.previewState&&config.flipZ==initialConfig.flipZ&&config.start==initialConfig.start&&config.layers==initialConfig.layers&&config.spawn==initialConfig.spawn&&config.fade==initialConfig.fade&&config.easing==initialConfig.easing&&config.rate==initialConfig.rate){onClose(nullptr);return;}
                if(!editing&&config.layers!=initialConfig.layers){
                    for(auto const& edit:inv.edits)if(edit.config.start==initialConfig.start)throw std::runtime_error("This parallax has Edit Area Scale sets. Keep Layers and GID Start unchanged so those sets remain linked.");
                }
            }
            if(inv.used.contains(config.spawn)&&!(replacing&&config.spawn==initialConfig.spawn))throw std::runtime_error("That Spawn GID is already used. Choose a new unused activation group.");
            if(!editing){
                auto remaining=replacing?inventory(ui->m_editorLayer,previous):inv;
                for(int id=layout.firstPoint;id<=layout.camera;++id)if(remaining.used.contains(id))throw std::runtime_error("Helper groups overlap existing groups. Change GID Start.");
                for(int i=0;i<config.layers;++i)if(remaining.effects.contains(layout.layer(i)))throw std::runtime_error("Effect IDs overlap an existing rig. Resolve the Group ID conflict.");
            }else{
                for(int i=0;i<initialConfig.layers;++i)if(!inv.effects.contains(Layout(initialConfig).layer(i)))throw std::runtime_error("The original rig is no longer complete. Reopen Parallen.");
            }
            auto win=CCDirector::sharedDirector()->getWinSize();auto p=ui->m_editorLayer->m_objectLayer->convertToNodeSpace(win/2);
            if(replacing)p=CCPoint{(float)replacementX,(float)replacementY};
            if(editing&&replacing)p.x-=30;
            p.x=float(std::floor(p.x/30)*30+15);p.y=float(std::floor(p.y/30)*30+15);
            auto objects=editing?generateEdit(config,p.x,p.y):parralen::generate(config,p.x,p.y);
            if(editing&&!changed){for(int i=0;i<config.layers;++i){objects[i+1][233]=number(original[i]);objects[i+1][235]=number(original[i]);}}
            if(replacing&&!editing&&!changed){int i=0;for(auto& object:objects)if(integer(object,1)==3008){object[233]=number(original[i]);object[235]=number(original[i]);++i;}}
            if(labelAreaGroups){std::vector<Object> labels;for(auto const& object:objects){int type=integer(object,1);if(type!=3008&&type!=3013)continue;int gid=integer(object,51);labels.push_back(areaScaleGroupLabel(config.spawn,gid,real(object,2),real(object,3)));}objects.insert(objects.end(),labels.begin(),labels.end());}
            if(editing){objects.push_back(rigMarker(config.spawn,p.x+30,p.y));auto metadata=configObjects(config,p.x+30,p.y);objects.insert(objects.end(),metadata.begin(),metadata.end());}
            int number=editing?rigIndex+1:1;
            if(!editing)for(auto const& rig:inv.rigs)if(rig.spawn!=initialConfig.spawn&&rig.config.start<config.start)++number;
            objects.push_back(rigNumber(config.spawn,number,p.x+(editing?60:30),p.y));

            if(generateTests&&!editing){TestStyle style;style.objectID=previewView->selectedObjectID();style.scale=previewView->selectedObjectScale();style.warpX=expandedState->transform.x;style.warpY=expandedState->transform.y;style.rotation=expandedState->transform.rotation;style.flipZ=expandedState->flipZ;
                style.first={double(expandedState->color1.r),double(expandedState->color1.g),double(expandedState->color1.b)};style.last={double(expandedState->color2.r),double(expandedState->color2.g),double(expandedState->color2.b)};
                auto base=ui->m_editorLayer->m_effectManager->colorForIndex(1004);style.base={double(base.r),double(base.g),double(base.b)};
                auto squares=testObjects(config,p.x+60,p.y,&style);objects.insert(objects.end(),squares.begin(),squares.end());}
            Ref<CCArray> replaced=CCArray::create();if(replacing)for(auto object:CCArrayExt<GameObject*>(previous))replaced->addObject(object);
            std::map<int,int> remap;std::set<int> manuallyChanged;
            if(editing||replacing)for(int i=0;i<initialConfig.layers;++i){int target=-1;
                if(initialConfig.positions.size()==size_t(initialConfig.layers)){for(int j=0;j<config.layers;++j)if(std::abs(initialConfig.positions[i]-config.positions[j])<1e-8){target=j;break;}}
                else if(i<config.layers)target=i;
                if(target>=0&&Layout(initialConfig).layer(i)!=layout.layer(target)){remap[Layout(initialConfig).layer(i)]=layout.layer(target);if(config.manualIDs[target])manuallyChanged.insert(Layout(initialConfig).layer(i));}}
            if(!remap.empty())regroupLevel(ui,remap,objects,replaced->count()?replaced.data():nullptr,manuallyChanged);
            else if(replaced->count())replaceParallax(ui,replaced,objects);else insert(ui,objects);onClose(nullptr);
        }catch(std::exception const&e){FLAlertLayer::create("Cannot generate",e.what(),"OK")->show();}
    }
    double replacementX=0,replacementY=0;
    std::vector<double> previewBaseline;
    bool setup(EditorUI* editor,std::optional<Rig> const& rig,int index,GameObject* selectedMarker,bool modifyExisting,Inventory const* supplied){
        if(!Popup::init(500,316))return false;ui=editor;setupObjectMode=modifyExisting;editing=rig.has_value()&&(!modifyExisting||rig->editSet);rigIndex=index;
        auto started=std::chrono::steady_clock::now();
        auto inv=supplied?*supplied:inventory(ui->m_editorLayer);
        if(rig){
            config=rig->config;original=rig->original;changed=false;rigSpawn=rig->spawn;replacing=modifyExisting||rig->editSet;
            previewBaseline=rig->editSet?rig->baseline:rig->original;
            if(replacing){
                replacementX=rig->x;replacementY=rig->y;previous=CCArray::create();
                openingInventory.emplace();
                for(auto object:CCArrayExt<GameObject*>(ui->m_editorLayer->m_objects)){
                    auto saved=object->getSaveString(ui->m_editorLayer);
                    auto data=parse(saved);
                    if((rig->editSet?belongsToEditSet(data,config):belongsToBaseRig(data,config))||object==selectedMarker){previous->addObject(object);previousState[object]=saved;}
                    else collectReferencedGroups(data,openingInventory->used);
                }
            }else config.spawn=unusedSpawn(inv.used);
        }
        else{
            config=factoryConfig();auto defaults=Mod::get()->getSavedValue<std::string>("user-defaults","");if(auto saved=decodeConfig(defaults))config=*saved;
            config.spawn=unusedSpawn(inv.used);
        }
        if(!rig&&!inv.rigs.empty()){
            int start=Layout(inv.rigs.back().config).camera+1;
            if(start+config.layers+(config.layers+8)/9+2>maxGroup)start=1;shiftStart(config,start);
            config.spawn=unusedSpawn(inv.used);
        }
        if(!config.previewState.empty())expandedState->decode(config.previewState);
        if(!rig)config.flipZ=Mod::get()->getSavedValue<bool>("default-flip-z-order",config.flipZ);
        expandedState->flipZ=config.flipZ;expandedState->valueSnapping=Mod::get()->getSavedValue<bool>("default-value-snapping",true);syncSnapDefaults();
        if(!rig){config.distance=std::clamp(std::round(config.distance*10)/10,1.,30.);config.focal=std::clamp(config.focal,minimumFocal,1.);if(config.above<1||config.below<1){config.above=std::max(1,config.above);config.below=std::max(1,config.below);config.layers=config.above+config.below+1;config.ids.clear();}}
        initializeRows(config);
        if(!rig){double floor=safeFocalMinimum(config);if(config.focal<floor){config.focal=floor;for(int i=0;i<config.layers;++i)if(!config.inserted[i]&&!config.manualScales[i])config.overrides[i]=0;}}
        if(rig){migratePerspective(config,original);for(int i=0;i<config.layers;++i)if(config.perspective&&!config.inserted[i]&&!config.manualScales[i])config.overrides[i]=0;config.snap=false;initialConfig=config;initialConfig.helperStart=Layout(rig->config).firstPoint;initialConfig.spawn=rig->spawn;}
        // Replacement excludes its owned objects; new/edit setup can reuse the toolbar scan.
        if(!openingInventory)openingInventory=inv;
        reserveHelpers();
        if(!rig)initialConfig=config;
        generateTests=Mod::get()->getSavedValue<bool>("default-generate-tests",true);labelAreaGroups=Mod::get()->getSavedValue<bool>("default-label-area-groups",true);initialLabelAreaGroups=labelAreaGroups;disableWarnings=Mod::get()->getSavedValue<bool>("default-disable-warnings",false);
        setTitle(replacing?fmt::format("Edit Parallax {}{}",index+1,editing?" - Edit Set":""):fmt::format("{} Parallax {}",editing?"Edit":"New",editing?index+1:(int)inv.rigs.size()+1),"goldFont.fnt",.5f,20);
        fit(this,m_mainLayer,500,316);
        m_mainLayer->setScale(m_mainLayer->getScale()*.9f);
        m_closeBtn->setVisible(false);m_closeBtn->setEnabled(false);
        float controlsCentre=(preview.getMaxX()+list.getMinX())/2;
        field("min","Min Scale",fmt::format("{:.3f}",config.minimum),291,264,44);
        addSlider(2,controlsCentre,238,(float)((config.minimum-.01)/.99));
        field("max","Max Scale",fmt::format("{:.3f}",config.maximum),291,212,44);
        addSlider(3,controlsCentre,editing?179:185.5f,(float)(std::log10(config.maximum)/2));
        field("layers",editing?"":"Layers",std::to_string(config.layers),291,159,44,!editing);
        field("start",editing?"":"GID Start",std::to_string(config.start),291,106,44,!editing);
        if(editing){
            // Keep immutable rig values available to validation without showing
            // controls absent from the Edit layout.
            inputs.at("layers")->setVisible(false);inputs.at("start")->setVisible(false);
        }else addSlider(1,controlsCentre,132.5f,(config.layers-3)/247.f);
        if(config.perspective){
            for(auto key:{"min","max","layers"}){inputs.at(key)->setVisible(false);inputs.at(key)->setEnabled(false);if(fieldLabels.contains(key))fieldLabels.at(key)->setVisible(false);}
            sliders.at(2)->setValue(float(layerCountSliderValue(config.above)));sliders.at(3)->setValue(float(layerCountSliderValue(config.below)));
            field("above","Layers Above",std::to_string(config.above),291,264,44,!editing);
            field("below","Layers Below",std::to_string(config.below),291,212,44,!editing);
            if(editing){inputs.at("below")->setVisible(false);fieldLabels.at("below")->setVisible(false);sliders.at(2)->setVisible(false);sliders.at(3)->setVisible(false);}
            field("distance","Z Spacing",fmt::format("{:.1f}",config.distance),291,editing?264:166,44);
            field("zshift","Z Shift",number(config.zShift),291,editing?211:117,44);
            addSlider(4,controlsCentre,editing?240:145,std::clamp(float((config.distance-1)/29),0.f,1.f));
            addSlider(5,controlsCentre,editing?187:96,float(zShiftSliderValue(config.zShift)));
            if(editing){inputs.at("above")->setVisible(false);fieldLabels.at("above")->setVisible(false);}
            else{inputs.at("below")->setPositionY(215);fieldLabels.at("below")->setPositionY(215);sliders.at(2)->setPositionY(sliders.at(2)->getPositionY()+5);sliders.at(3)->setPositionY(sliders.at(3)->getPositionY()+8.5f);}
            if(sliders.contains(1))sliders.at(1)->setVisible(false);
        }
        field("spawn","GID Spawn",std::to_string(config.spawn),291,editing?146:66,44);
        label(m_mainLayer,"Layer",363,266,.21f);label(m_mainLayer,"Scale",409,266,.21f);label(m_mainLayer,"Group ID",460,266,.21f);
        easingProbe=CCNode::create();m_mainLayer->addChild(easingProbe);
        if(editing){
            field("fade","Move Time",fmt::format("{:.2f}",config.fade),291,80,44);
            addSlider(6,controlsCentre,59,float(config.fade/5));
            iconButton(m_buttonMenu,"GJ_optionsBtn_001.png",controlsCentre-31,132,.22f,[this]{
                if(auto p=EasingWindow::create(config,[this](Config const& c){config.easing=c.easing;config.rate=c.rate;config.fade=c.fade;easingIndex=c.easing;inputs.at("fade")->setString(fmt::format("{:.2f}",c.fade));cycleEase(0);},expandedState->valueSnapping,snappingDefaults))p->show();
            })->setID("parralen-native-tip:Easing settings");
            label(m_mainLayer,"Easing",controlsCentre,132,.36f,"goldFont.fnt");
            iconButton(m_buttonMenu,"GJ_arrow_01_001.png",controlsCentre-51,108,.3f,[this]{cycleEase(-1);});
            easingIndex=config.easing;
            easeLabel=label(m_mainLayer,easeNames[easingIndex],controlsCentre,108,.3f);easeLabel->limitLabelWidth(79,.3f,.12f);
            iconButton(m_buttonMenu,"GJ_arrow_01_001.png",controlsCentre+51,108,.3f,[this]{cycleEase(1);},180,true);
        }
        float valueRight=sliderRightEdge(m_mainLayer,sliders.at(2));
        for(auto const& [key,input]:inputs)input->setPositionX(valueRight-input->getScaledContentSize().width/2);
        float trackWidth=2*(valueRight-controlsCentre);
        float labelRight=valueRight-44-10;
        for(auto const& [key,title]:fieldLabels){
            title->setAnchorPoint({1,.5f});title->setPositionX(labelRight);
            title->limitLabelWidth(std::max(20.f,trackWidth-44-10),.28f,.18f);
        }
        if(config.perspective){
            float headingY=editing?158:80,boxY=editing?158:61;
            for(auto entry:{std::pair{"start",controlsCentre-26},std::pair{"spawn",controlsCentre+26}}){
                if(editing&&std::string(entry.first)=="start"){inputs.at("start")->setVisible(false);if(fieldLabels.contains("start"))fieldLabels.at("start")->setVisible(false);continue;}
                if(editing){auto input=inputs.at("spawn");input->setPosition({valueRight-input->getScaledContentSize().width/2,158});auto title=fieldLabels.at("spawn");title->setPosition({labelRight,158});title->setAnchorPoint({1,.5f});title->limitLabelWidth(std::max(20.f,trackWidth-54),.28f,.18f);continue;}
                inputs.at(entry.first)->setVisible(true);inputs.at(entry.first)->setPosition({entry.second,boxY});
                if(!fieldLabels.contains(entry.first))fieldLabels[entry.first]=label(m_mainLayer,"GID Start",entry.second,headingY,.22f);
                auto title=fieldLabels.at(entry.first);title->setAnchorPoint({.5f,.5f});title->setPosition({entry.second,headingY});title->limitLabelWidth(49,.22f,.17f);title->setVisible(true);
            }
        }
        if(config.perspective){float left=2*controlsCentre-valueRight;
            for(auto key:{"above","below","distance","zshift"})if(fieldLabels.contains(key)){auto title=fieldLabels.at(key);title->setAnchorPoint({0,.5f});title->setPositionX(left);title->limitLabelWidth(labelRight-left,.28f,.18f);}
            if(!editing){float top=list.getMaxY()-inputs.at("above")->getScaledContentSize().height/2,step=(top-61)/4;
                int row=0;for(auto item:{std::pair{"above",2},std::pair{"below",3},std::pair{"distance",4},std::pair{"zshift",5}}){float y=top-step*row++;inputs.at(item.first)->setPositionY(y);fieldLabels.at(item.first)->setPositionY(y);auto slider=sliders.at(item.second);auto g=slider->m_groove;auto actual=m_mainLayer->convertToNodeSpace(g->convertToWorldSpace(g->getContentSize()/2));slider->setPosition(slider->getPosition()+CCPoint{controlsCentre,y-21}-actual);}
                inputs.at("start")->setPositionX(left+inputs.at("start")->getScaledContentSize().width/2);inputs.at("spawn")->setPositionX(valueRight-inputs.at("spawn")->getScaledContentSize().width/2);
                for(auto key:{"start","spawn"})fieldLabels.at(key)->setPositionX(inputs.at(key)->getPositionX());
            }
        }
        if(editing){
            float left=2*controlsCentre-valueRight;
            for(auto key:{"distance","zshift","spawn","fade"})if(fieldLabels.contains(key)){
                auto title=fieldLabels.at(key);title->setAnchorPoint({0,.5f});title->setPositionX(left);title->limitLabelWidth(labelRight-left,.28f,.18f);
            }
            if(config.perspective){float top=list.getMaxY()-inputs.at("distance")->getScaledContentSize().height/2,step=(top-160)/2;
                int row=0;for(auto key:{"distance","zshift","spawn"}){float y=top-row++*step;inputs.at(key)->setPositionY(y);fieldLabels.at(key)->setPositionY(y);
                    int tag=std::string(key)=="distance"?4:std::string(key)=="zshift"?5:0;
                    if(tag){auto slider=sliders.at(tag);auto g=slider->m_groove;auto actual=m_mainLayer->convertToNodeSpace(g->convertToWorldSpace(g->getContentSize()/2));slider->setPosition(slider->getPosition()+CCPoint{controlsCentre,y-21}-actual);}
                }
            }
        }
        float snvLeft=2*controlsCentre-valueRight;
        float leftRail=(preview.getMaxX()+snvLeft)/2,rightRail=(valueRight+list.getMinX())/2;
        surface=Surface::create();surface->setContentSize({500,316});m_mainLayer->addChild(surface);
        drawing=CCDrawNode::create();surface->addChild(drawing);
        auto graphClip=roundedClip(graphPanel,7);graphClipNode=graphClip;surface->addChild(graphClip);
        graphDrawing=CCDrawNode::create();graphClip->addChild(graphDrawing);
        axisLabels=CCNode::create();m_mainLayer->addChild(axisLabels,3);
        surface->began=[this](CCPoint p){
            dragMode=0;
            if(!list.containsPoint(p)&&!CCRect{319,183,20,94}.containsPoint(p))selectedRow=-1;
            if(!curveExpanded&&list.containsPoint(p)){for(int i=0;i<(int)rowNodes.size();++i)if(rowNodes[i]->boundingBox().containsPoint(rows->m_contentLayer->convertToNodeSpace(surface->convertToWorldSpace(p)))){selectedRow=i;break;}return false;}
            constexpr float pointHitRadius = 5.f;
            const CCPoint first = graph.origin;
            const CCPoint last{graph.getMaxX(), graph.getMaxY()};
            const bool nearEndpoint = (p-first).getLengthSq() <= pointHitRadius*pointHitRadius
                || (p-last).getLengthSq() <= pointHitRadius*pointHitRadius;
            if (!values.empty() && nearEndpoint) {
                const bool nearFirst = (p-first).getLengthSq() <= (p-last).getLengthSq();
                selectedRow = nearFirst ? 0 : config.layers-1;
                dragMode = 1;
                return true;
            }
            if(graph.containsPoint(p))dragMode=1;
            if(dragMode){drag(p);return true;}return false;
        };
        surface->moved=[this](CCPoint p){drag(p);};surface->ended=[this]{dragMode=0;};
        auto listClip=roundedClip({list.origin.x+1,list.origin.y+1,list.size.width-2,list.size.height-2},6);m_mainLayer->addChild(listClip,5);
        rows=ScrollLayer::create(CCSize{list.size.width-2,list.size.height-24});rows->setAnchorPoint({0,0});rows->setPosition(list.origin+CCPoint{1,1});listClip->addChild(rows);
        blankButton(m_buttonMenu,leftRail,91,[this]{resetCurve();})->setID("parralen-tip:Reset curve");
        blankButton(m_buttonMenu,leftRail,127,[this]{curveLayout(true);})->setID("parralen-tip:Expand curve");
        blankButton(m_buttonMenu,leftRail,229,[this]{dragMode=0;if(previewView)previewView->resetView();})->setID("parralen-tip:Reset preview view");
        if(!setupObjectMode&&(editing||replacing)){playToggle=blankButton(m_buttonMenu,leftRail,193,[this]{play();});playToggle->setID("parralen-tip:Play original to edited");}
        blankButton(m_buttonMenu,leftRail,265,[this]{
            previewLayout(true);
        })->setID("parralen-tip:Expand preview");
        listButtons.push_back(blankButton(m_buttonMenu,rightRail,265,[this]{addRow(true);}));
        listButtons.push_back(blankButton(m_buttonMenu,rightRail,229,[this]{addRow(false);}));
        listButtons.push_back(blankButton(m_buttonMenu,rightRail,193,[this]{removeRow();}));
        for(int i=0;i<3;++i)listButtons[i]->setID("parralen-tip:"+std::string(i==0?"Insert above selected layer":i==1?"Insert below selected layer":i==2?"Remove selected layer":"Reserved"));
        for(auto b:listButtons){b->setEnabled(!editing);b->setVisible(!editing);}
        float actionX=(preview.getMaxX()+list.getMinX())/2;
        auto actionSprite=ButtonSprite::create(replacing?"Apply":"Generate",0,0,.45f,false,"goldFont.fnt","GJ_button_01.png",28.5f);
        auto action=CCMenuItemExt::createSpriteExtra(actionSprite,[this](auto){generate();});action->setPosition({actionX,26});m_buttonMenu->addChild(action);
        auto actionSize=actionSprite->getScaledContentSize();action->setContentSize(actionSize);actionSprite->setAnchorPoint({.5f,.5f});actionSprite->setPosition(actionSize/2);
        float actionHalf=actionSize.width/2;
        auto buttonMeasure=CircleButtonSprite::create(CCNode::create());buttonMeasure->setScale(.57f);
        auto settingsSprite=CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        settingsSprite->setScale(buttonMeasure->getScaledContentSize().width/settingsSprite->getContentSize().width);
        auto settings=CCMenuItemExt::createSpriteExtra(settingsSprite,[this](auto){openSettings();});
        settings->setPosition({(preview.getMaxX()+actionX-actionHalf)/2,26});m_buttonMenu->addChild(settings);
        settings->setID("parralen-tip:Parallen settings");
        auto xButton=blankButton(m_buttonMenu,(actionX+actionHalf+list.getMinX())/2,26,[this]{onClose(nullptr);});
        putButtonIcon(xButton,buttonGlyph(ButtonIcon::Exit));xButton->setID("parralen-tip:Exit Parallen");
        status=label(m_mainLayer,"",250,5,.18f);status->limitLabelWidth(460,.18f,.1f);
        refresh();rows->scrollToTop();
        // Capture the compact layout once, preserving controls intentionally
        // hidden in Edit. Expanded controls live in the same main layer.
        for(auto node:CCArrayExt<CCNode*>(m_mainLayer->getChildren()))
            if(node!=m_bgSprite&&node!=m_title&&node!=m_buttonMenu)compactControls.emplace_back(node,node->isVisible());
        for(auto node:CCArrayExt<CCNode*>(m_buttonMenu->getChildren()))
            if(node!=m_closeBtn)compactControls.emplace_back(node,node->isVisible());
        previewView=PreviewView::create(ui,m_mainLayer,expandedState,values,[this]{previewLayout(false);},(!setupObjectMode&&(editing||replacing))?std::function<void()>([this]{play();}):std::function<void()>{});
        if(!previewView)return false;previewView->setVisibleLayers(previewLayerVisibility(config));m_mainLayer->addChild(previewView,10);
        previewView->switchWindow=[this]{curveLayout(true);};
        curveExpandedControls=CCNode::create();m_mainLayer->addChild(curveExpandedControls,12);
        auto curveMenu=CCMenu::create();curveMenu->setAnchorPoint({0,0});curveMenu->ignoreAnchorPointForPosition(false);curveMenu->setContentSize({500,316});curveMenu->setPosition({0,0});curveExpandedControls->addChild(curveMenu);
        blankButton(curveMenu,previewMath::expandedButtonX(8),34,[this]{curveLayout(false);})->setID("parralen-tip:Collapse curve");blankButton(curveMenu,previewMath::expandedButtonX(7),34,[this]{curveLayout(false);previewLayout(true);})->setID("parralen-tip:Switch to preview");
        if(!setupObjectMode&&(editing||replacing))blankButton(curveMenu,editing?361.f:previewMath::expandedButtonX(5),editing?83.f:34.f,[this]{play();})->setID("parralen-tip:Play Animation");
        blankButton(curveMenu,previewMath::expandedButtonX(6),34,[this]{resetCurve();})->setID("parralen-tip:Reset curve");
        if(config.perspective){
            for(auto item:{std::tuple{"above","Layers Above",2,259.f},std::tuple{"below","Layers Below",3,95.f},std::tuple{"distance","Z Spacing",4,125.f},std::tuple{"zshift","Z Shift",5,89.f}}){
                auto [key,title,tag,y]=item;if(editing&&(std::string(key)=="above"||std::string(key)=="below"))continue;
                bool underGrid=tag==4||tag==5;float x=underGrid?(tag==4?168.f:274.666667f):415.5f;
                if(underGrid)y=46;
                if(!underGrid){auto backing=CCDrawNode::create();roundedShape(backing,{348,tag==2?234.f:70.f,135,38},4,{0,0,0,.6f});curveExpandedControls->addChild(backing);}
                auto name=label(curveExpandedControls,title,underGrid?x:354,y,underGrid?.28f:.21f);name->setAnchorPoint(underGrid?CCPoint{.5f,.5f}:CCPoint{0,.5f});name->limitLabelWidth(70,underGrid?.28f:.21f,.16f);
                auto input=TextInput::create(56,"");input->setScale(underGrid?.7f:.55f);input->setPosition({underGrid?x+31:465,y});input->setCommonFilter((tag==2||tag==3)?CommonFilter::Uint:CommonFilter::Float);input->setFontScale(underGrid?.5f:.45f);input->setString(inputs.at(key)->getString());curveExpandedControls->addChild(input,5);curveOverlayInputs[key]=input;
                
                input->setCallback([this,key](std::string const& value){if(overlaySyncing)return;inputs.at(key)->setString(value);readFields();});
                auto slider=sizedSlider(this,menu_selector(SetupWindow::onSlider),underGrid?94.666667f:110);slider->getThumb()->setTag(tag);slider->setLiveDragging(true);placeSlider(curveExpandedControls,slider,{x,underGrid?22.f:y-16},.9f,5);curveOverlaySliders.push_back(slider);
                float right=sliderRightEdge(curveExpandedControls,slider),left=2*x-right;
                input->setPositionX(right-input->getScaledContentSize().width/2);
                name->setAnchorPoint({0,.5f});name->setPositionX(left);
                name->limitLabelWidth(input->getPositionX()-input->getScaledContentSize().width/2-left-3,underGrid?.28f:.21f,.16f);
            }
            std::vector<CCRect> regions;if(!editing){regions.push_back({348,70,135,38});regions.push_back({348,234,135,38});}if(editing&&!setupObjectMode)regions.push_back({348,70,26,26});previewView->setSidebarControlRegions(regions);
            syncCurveOverlay();enableCurveOverlay(false);
        }
        pointPopup=CCNode::create();curveExpandedControls->addChild(pointPopup,30);
        auto pointBox=NineSlice::create("square02_001.png");pointBox->setContentSize({74,29});pointBox->setColor({70,34,17});pointBox->setOpacity(235);pointPopup->addChild(pointBox);
        pointMeasure=CCLabelBMFont::create("","bigFont.fnt");pointMeasure->setScale(.23f);pointText=label(pointPopup,"",0,0,.23f);pointPopup->setVisible(false);
        constexpr float focalX=61.333333f,curveSliderLength=94.666667f;
        focalSlider=sizedSlider(this,menu_selector(SetupWindow::onSlider),curveSliderLength);focalSlider->getThumb()->setTag(10);focalSlider->setValue(float(focalStrengthSliderValue(config.focalStrength)));focalSlider->setLiveDragging(true);placeSlider(curveExpandedControls,focalSlider,{focalX,22},.9f,8);
        auto focalName=label(curveExpandedControls,"Focal\nLength",14,46,.28f);focalName->setAnchorPoint({0,.5f});
        auto focalInput=TextInput::create(56,"");focalInput->setScale(.7f);focalInput->setPosition({sliderRightEdge(curveExpandedControls,focalSlider)-focalInput->getScaledContentSize().width/2,46});focalInput->setCommonFilter(CommonFilter::Float);focalInput->setFontScale(.5f);curveExpandedControls->addChild(focalInput,5);curveOverlayInputs["focal"]=focalInput;
        focalName->limitLabelWidth(focalInput->getPositionX()-focalInput->getScaledContentSize().width/2-17,.28f,.16f);
        focalInput->setCallback([this](std::string const& text){if(overlaySyncing)return;try{size_t end;double value=std::stod(text,&end);if(end!=text.size()||!std::isfinite(value)||value<.5||value>2)return;config.focalStrength=value;for(int i=0;i<config.layers;++i)if(!config.inserted[i]&&!config.manualScales[i])config.overrides[i]=0;changed=true;playing=false;refresh();}catch(...){} });
        syncCurveOverlay();enableCurveOverlay(false);
        curveExpandedControls->setVisible(false);focalSlider->m_touchLogic->setTouchEnabled(false);
        focalSlider->setID("parralen-tip:Focal Length");
        iconButton(m_buttonMenu,"GJ_infoIcon_001.png",18,298,1.f,[this]{showInfo();});
        std::function<void(CCNode*)> collectButtonIcons=[&](CCNode* node){if(node->getID().view().starts_with("parralen-tip:")){if(auto button=typeinfo_cast<CCMenuItemSpriteExtra*>(node)){auto glyph=glyphForTip(node->getID().view().substr(13));if(glyph!=ButtonIcon::None)putButtonIcon(button,buttonGlyph(glyph));}}for(auto child:CCArrayExt<CCNode*>(node->getChildren()))collectButtonIcons(child);};collectButtonIcons(m_mainLayer);
        openingInventory.reset();
        log::info("Parallen setup: {:.1f} ms (expanded palette deferred)",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count());
        scheduleUpdate();return true;
    }
    void cycleEase(int delta){easingIndex=(easingIndex+delta+19)%19;config.easing=easingIndex;easeLabel->setString(easeNames[easingIndex]);easeLabel->limitLabelWidth(79,.3f,.12f);playing=false;}
    void line(CCPoint a,CCPoint b,ccColor4F c,float width=.6f){graphDrawing->drawSegment(a,b,width,c);}
    void box(CCRect r,ccColor4F fill,ccColor4F border){CCPoint p[4]={r.origin,r.origin+CCPoint{r.size.width,0},r.origin+CCPoint{r.size.width,r.size.height},r.origin+CCPoint{0,r.size.height}};drawing->drawPolygon(p,4,fill,.6f,border);}
    void update(float dt)override{
        if(values.empty()||values.size()!=size_t(config.layers)||config.positions.size()!=values.size()||config.inserted.size()!=values.size())return;
        if(inputs.contains("fade")){bool focused=inputs.at("fade")->isFocused();if(moveTimeFocused&&!focused&&error.empty())inputs.at("fade")->setString(fmt::format("{:.2f}",config.fade));moveTimeFocused=focused;}
        if(curveExpanded)syncCurveOverlay();
        int greenRow=midpointIndex(config);
        auto rowVisibility=previewLayerVisibility(config);
        bool rowFocused=listFocused();if(rowWasFocused&&!rowFocused)refresh();rowWasFocused=rowFocused;
        for(size_t i=0;i<rowLayerLabels.size()&&i<values.size();++i){ccColor3B color=!rowVisibility[i]?(i==size_t(greenRow)?ccColor3B{180,80,255}:ccColor3B{255,60,60}):config.inserted[i]?ccColor3B{255,153,26}:i==size_t(greenRow)?ccColor3B{102,255,51}:ccColor3B{255,255,255};rowLayerLabels[i]->setColor(color);if(i*2+1<rowInputs.size()){rowInputs[i*2]->setTextColor({color.r,color.g,color.b,255});rowInputs[i*2+1]->setTextColor({color.r,color.g,color.b,255});}}
        for(int i=0;i<(int)rowHighlights.size();++i){auto d=rowHighlights[i];d->clear();if(conflicts.contains(i))roundedShape(d,{1,1,list.size.width-4,22},4,{1,.1f,.1f,.55f});else if(i==selectedRow)roundedShape(d,{1,1,list.size.width-4,22},4,{.3f,1,.2f,.25f});if(i==selectedRow)roundedShape(d,{1,1,list.size.width-4,22},4,{0,0,0,0},{.4f,1,.2f,1},.5f);}
        for(auto entry:{std::pair{"min",&minFocused},std::pair{"max",&maxFocused}}){
            auto input=inputs.at(entry.first);bool focused=input->isFocused();
            if(*entry.second&&!focused&&error.empty())input->setString(fmt::format("{:.3f}",entry.first==std::string("min")?config.minimum:config.maximum));
            *entry.second=focused;
        }
        if(inputs.contains("distance")){auto input=inputs.at("distance");bool focused=input->isFocused();if(spacingWasFocused&&!focused&&error.empty())input->setString(fmt::format("{:.1f}",config.distance));spacingWasFocused=focused;}
        if(sliders.contains(6))sliders.at(6)->setValue(std::clamp(float(config.fade/5),0.f,1.f));
        if(playToggle)toggleOpacity(playToggle,true);
        if(playing)elapsed+=std::max(0.f,dt);
        dt=std::clamp(dt,0.f,.1f);
        bool wasPlaying=playing;
        double blend=1;
        if(playing&&easingAction){
            float delay=editing&&!replacing?.2f:0;
            double progress=elapsed<delay?0:config.fade==0?1:(elapsed-delay)/config.fade;
            easingAction->update((float)std::clamp(progress,0.,1.));blend=easingProbe->getPositionX();
            if(elapsed>=delay+config.fade)playing=false;
        }
        auto displayedValues=values;
        if((editing||replacing)&&wasPlaying)displayedValues=transitionValues(previewBaseline,values,blend);
        if(!rowFocused&&wasPlaying)for(size_t i=0;i<displayedValues.size()&&i*2<rowInputs.size();++i)rowInputs[i*2]->setString(fmt::format("{:.4f}",displayedValues[i]));
        // Fit the axes to the currently displayed curve, including eased frames.
        double graphMin=*std::min_element(displayedValues.begin(),displayedValues.end()),graphMax=*std::max_element(displayedValues.begin(),displayedValues.end());
        if(curveExpanded&&axisLabels->getChildrenCount()>=18)for(int tick=0;tick<=8;++tick){auto text=fmt::format("{:.1f}",std::lerp(graphMin,graphMax,tick/8.));static_cast<CCLabelBMFont*>(axisLabels->getChildren()->objectAtIndex(tick*2))->setString(text.c_str());auto depth=fmt::format("{:.1f}",layerDepth(config,std::lerp(config.positions.front(),config.positions.back(),tick/8.)));static_cast<CCLabelBMFont*>(axisLabels->getChildren()->objectAtIndex(tick*2+1))->setString(depth.c_str());}
        if(selectedRow>=0)previewView->setSelectedLayer(selectedRow);
        previewView->setVisibleLayers(rowVisibility);previewView->setRestingValues(values);previewView->setValues(displayedValues);previewView->update(dt);
        drawing->clear();graphDrawing->clear();
        constexpr ccColor4F gridBackground{161/255.f,88/255.f,44/255.f,1},gridInk{148/255.f,78/255.f,39/255.f,1};
        constexpr ccColor4F panelBorder{130/255.f,64/255.f,32/255.f,1};
        constexpr float borderWidth=1;
        roundedShape(drawing,graphPanel,7,gridBackground,panelBorder,borderWidth);
        if(!curveExpanded){roundedShape(drawing,preview,7,{0,0,0,1});roundedShape(drawing,list,7,{161/255.f,88/255.f,44/255.f,1},panelBorder,borderWidth);}
        for(int i=0;i<=8;++i){float x=graph.origin.x+graph.size.width*i/8.f,y=graph.origin.y+graph.size.height*i/8.f;float thickness=borderWidth*(i%2?.25f:.5f);
            line({x,graph.origin.y},{x,graph.getMaxY()},gridInk,thickness);line({graph.origin.x,y},{graph.getMaxX(),y},gridInk,thickness);}
        if(values.empty())return;
        auto point=[this,&displayedValues,graphMin,graphMax](int i){double fraction=previewMath::graphFraction(displayedValues[i],graphMin,graphMax);
            double span=config.positions.back()-config.positions.front();double x=span>0?(config.positions[i]-config.positions.front())/span:.5;
            if(graphMin==graphMax)fraction=x;
            if(i==0)fraction=0;else if(i==config.layers-1)fraction=1;
            return CCPoint{graph.origin.x+float(graph.size.width*x),graph.origin.y+(float)fraction*graph.size.height};};
        for(int i=1;i<config.layers;++i)line(point(i-1),point(i),{0,0,0,.5f},.45f);
        auto circle=[this](CCPoint centre,float radius,ccColor4F fill,ccColor4F border,float thickness){CCPoint polygon[24];for(int i=0;i<24;++i){float angle=i*6.2831853f/24;polygon[i]=centre+CCPoint{std::cos(angle)*radius,std::sin(angle)*radius};}graphDrawing->drawPolygon(polygon,24,fill,thickness,border);};
        for(int i=0;i<config.layers;++i){bool inserted=i<(int)config.inserted.size()&&config.inserted[i];circle(point(i),config.layers>200?.4f:.75f,!rowVisibility[i]?(i==greenRow?ccColor4F{180/255.f,80/255.f,1,1}:ccColor4F{1,.15f,.15f,1}):inserted?ccColor4F{1,.5f,.1f,1}:i==greenRow?ccColor4F{.4f,1,.2f,1}:ccColor4F{1,1,1,1},{0,0,0,0},0);if(i==selectedRow)circle(point(i),2.2f,{0,0,0,0},{.4f,1,.2f,1},.5f);}
        pointPopup->setVisible(curveExpanded&&selectedRow>=0&&selectedRow<config.layers);
        if(pointPopup->isVisible()){
            auto details=pointDetails(config,displayedValues,selectedRow);auto selected=point(selectedRow);
            double raw=uncappedPointScale(config,selectedRow);bool red=!rowVisibility[selectedRow]||(details->scale>=60&&std::abs(raw)>60);double shown=red?raw:details->scale;
            auto fits=[&](std::string const& value){pointMeasure->setString(("S: "+value).c_str());return pointMeasure->getScaledContentSize().width<=67;};
            std::string scaleText;for(int decimals=2;decimals>=0;--decimals){auto candidate=fmt::format("{:.{}f}",shown,decimals);if(std::isfinite(shown)&&fits(candidate)){scaleText=candidate;break;}}
            if(scaleText.empty()){std::string sign=std::signbit(shown)?"-":"",nines="9";while(fits(sign+nines+"9+"))nines+='9';scaleText=sign+nines+"+";}
            pointText->setColor(red?(selectedRow==greenRow?ccColor3B{180,80,255}:ccColor3B{255,60,60}):ccColor3B{255,255,255});pointText->setString(fmt::format("L: {}  Z: {:.1f}\nS: {}",layerLabel(config,selectedRow),details->z,scaleText).c_str());
            pointText->limitLabelWidth(67,.23f,.16f);
            CCPoint best;float bestScore=1e30f;int side=0;
            for(CCPoint delta:std::vector<CCPoint>{{0,21},{0,-21},{44,0},{-44,0}}){
                CCPoint candidate=selected+delta;candidate.x=std::clamp(candidate.x,graph.getMinX()+38,graph.getMaxX()-38);candidate.y=std::clamp(candidate.y,graph.getMinY()+16,graph.getMaxY()-16);
                CCRect bounds{candidate.x-38,candidate.y-16,76,32};float score=float(side++)*.01f;
                if(bounds.containsPoint(selected))score+=10000;
                for(int j=1;j<config.layers;++j){auto a=point(j-1),b=point(j);for(int k=0;k<=12;++k)if(bounds.containsPoint(a+(b-a)*(k/12.f)))score+=1;}
                if(score<bestScore){bestScore=score;best=candidate;}
            }pointPopup->setPosition(best);
        }


    }
public:
    void onClose(CCObject* sender)override{Popup::onClose(sender);}
    static SetupWindow* create(EditorUI* editor,std::optional<Rig> rig={},int index=0,GameObject* selectedMarker=nullptr,bool modifyExisting=false,Inventory const* supplied=nullptr){
        auto p=new SetupWindow;try{if(p->setup(editor,rig,index,selectedMarker,modifyExisting,supplied)){p->autorelease();return p;}}catch(std::exception const&e){FLAlertLayer::create("Parallen",e.what(),"OK")->show();}delete p;return nullptr;
    }
};
class StartWindow:public Popup{
    EditorUI* ui=nullptr;Inventory items;int selected=0;CCLabelBMFont* selection=nullptr;
    bool setup(EditorUI* editor,Inventory const* supplied){
        if(!Popup::init(240,220))return false;ui=editor;items=supplied?*supplied:inventory(ui->m_editorLayer);setTitle("Parallen","goldFont.fnt",.6f,20);fit(this,m_mainLayer,240,220);
        m_closeBtn->setVisible(false);m_closeBtn->setEnabled(false);
        auto okay=ButtonSprite::create("OK","goldFont.fnt","GJ_button_01.png",.7f);auto okayButton=CCMenuItemExt::createSpriteExtra(okay,[this](auto){onClose(nullptr);});okayButton->setPosition({120,12+okay->m_BGSprite->getScaledContentSize().height/2});m_buttonMenu->addChild(okayButton);
        iconButton(m_buttonMenu,"GJ_infoIcon_001.png",18,202,1.f,[]{
            if(auto help=InfoWindow::create({{"Built with ChatGPT","This mod was coded with ChatGPT."},{"New Parallax","Create a new parallax rig."},{"Edit Parallax","Create an animated change for the selected parallax."},{"Parallax Number","Use the arrows to choose a parallax in this level."},{"Generated Cog","After generating, select the numbered cog in the GD editor and press Edit Special to edit that parallax or Edit set."}},true,"Parallen Help"))help->show();
        });
        auto entry=[this](char const* title,float y,std::function<void()> action){
            auto sprite=ButtonSprite::create(title,.6f);
            auto b=CCMenuItemExt::createSpriteExtra(sprite,[action](auto){action();});b->setPosition({120,y});m_buttonMenu->addChild(b);
        };
        entry("New Parallax",156,[this]{auto p=SetupWindow::create(ui,{},0,nullptr,false,&items);if(p){p->show();onClose(nullptr);}});
        entry("Edit Parallax",115,[this]{if(items.rigs.empty()){FLAlertLayer::create("No parallax found","Generate a new rig first, or open a level containing a compatible rig.","OK")->show();return;}auto p=SetupWindow::create(ui,items.rigs[selected],selected,nullptr,false,&items);if(p){p->show();onClose(nullptr);}});
        auto box=NineSlice::create("square02_001.png");box->setContentSize({72,26});box->setPosition({120,74});box->setColor({0,0,0});box->setOpacity(85);m_mainLayer->addChild(box);
        selection=label(m_mainLayer,items.rigs.empty()?"0":"1",120,74,.55f);
        iconButton(m_buttonMenu,"GJ_arrow_01_001.png",67,74,.45f,[this]{choose(-1);});iconButton(m_buttonMenu,"GJ_arrow_01_001.png",173,74,.45f,[this]{choose(1);},180,true);
        label(m_mainLayer,fmt::format("{} {} in this level",items.rigs.size(),items.rigs.size()==1?"rig":"rigs"),120,50,.3f);return true;
    }
    void choose(int delta){if(items.rigs.empty())return;selected=std::clamp(selected+delta,0,(int)items.rigs.size()-1);selection->setString(std::to_string(selected+1).c_str());}
public:
    static StartWindow* create(EditorUI*ui,Inventory const* supplied=nullptr){auto p=new StartWindow;if(p->setup(ui,supplied)){p->autorelease();return p;}delete p;return nullptr;}
};
}






