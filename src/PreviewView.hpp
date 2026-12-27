#pragma once
#include <Geode/ui/ColorPickPopup.hpp>
#include "CubeIcon.hpp"

struct PreviewState {
    float zoom=1,previewZoom=.75f;
    bool legacyPreviewZoom=false;
    bool grid=true,cube=false,valueSnapping=true;
    float defaultPreviewZoom=.75f,defaultCameraZoom=1;
    int cubeLayer=-1;
    float navigation=1;
    CCPoint navigationPan{};
    ccColor3B color1{255,90,0},color2{255,0,11},background{40,125,255};
    bool scrolling=false,warp=false,selected=false,fit=true,gameplay=false;
    int speedIndex=1;
    double travelDistance=0;
    CCPoint view{},target{},singleAnchor{};
    previewMath::Warp transform;
    std::string frame="particle_01_001.png";
    bool flipZ=false; // Session state; serialized with the owning Config.
    PreviewState(bool restore=true){if(restore)decode(Mod::get()->getSavedValue<std::string>("default-preview-state",""));}
    std::string encode()const{std::ostringstream s;s<<std::setprecision(12)<<zoom<<' '<<fit<<' '<<navigation<<' '<<selected<<' '<<frame;for(auto c:{color1,color2,background})s<<' '<<int(c.r)<<' '<<int(c.g)<<' '<<int(c.b);s<<' '<<transform.x<<' '<<transform.y<<" P6 "<<previewZoom<<' '<<grid<<' '<<scrolling<<' '<<warp<<' '<<navigationPan.x<<' '<<navigationPan.y<<' '<<view.x<<' '<<view.y<<' '<<singleAnchor.x<<' '<<singleAnchor.y<<' '<<transform.rotation<<' '<<gameplay<<' '<<speedIndex<<' '<<cube<<' '<<cubeLayer;return s.str();}
    void decode(std::string const& text){std::istringstream s(text);PreviewState candidate(false);s>>candidate.zoom>>candidate.fit>>candidate.navigation>>candidate.selected>>candidate.frame;for(auto c:{&candidate.color1,&candidate.color2,&candidate.background}){int r=0,g=0,b=0;s>>r>>g>>b;*c={GLubyte(std::clamp(r,0,255)),GLubyte(std::clamp(g,0,255)),GLubyte(std::clamp(b,0,255))};}s>>candidate.transform.x>>candidate.transform.y;bool valid=bool(s);std::string extension;if(s>>extension){candidate.legacyPreviewZoom=extension=="P2";if((extension!="P2"&&extension!="P3"&&extension!="P4"&&extension!="P5"&&extension!="P6")||!(s>>candidate.previewZoom>>candidate.grid>>candidate.scrolling>>candidate.warp>>candidate.navigationPan.x>>candidate.navigationPan.y>>candidate.view.x>>candidate.view.y>>candidate.singleAnchor.x>>candidate.singleAnchor.y))valid=false;}
        if(valid&&(extension=="P5"||extension=="P6")&&!(s>>candidate.transform.rotation>>candidate.gameplay>>candidate.speedIndex))valid=false;
        if(valid&&extension=="P6"&&(!(s>>candidate.cube>>candidate.cubeLayer)||candidate.cubeLayer< -1||candidate.cubeLayer>8996))valid=false;
        if(valid&&(!std::isfinite(candidate.transform.rotation)||candidate.speedIndex<0||candidate.speedIndex>4))valid=false;
        if(valid&&extension!="P4"&&extension!="P5"&&extension!="P6")std::swap(candidate.color1,candidate.color2);
        candidate.target=candidate.view;
        if(valid&&std::isfinite(candidate.previewZoom)&&candidate.previewZoom>=.1&&candidate.previewZoom<=(candidate.legacyPreviewZoom?100:10)&&std::isfinite(candidate.view.x)&&std::isfinite(candidate.view.y)&&std::isfinite(candidate.navigationPan.x)&&std::isfinite(candidate.navigationPan.y)&&std::isfinite(candidate.singleAnchor.x)&&std::isfinite(candidate.singleAnchor.y)&&std::isfinite(candidate.zoom)&&std::isfinite(candidate.navigation)&&candidate.zoom>=.4&&candidate.zoom<=3&&candidate.navigation>=.02&&candidate.navigation<=50&&candidate.transform.x>=.05&&candidate.transform.x<=10&&candidate.transform.y>=.05&&candidate.transform.y<=10)*this=candidate;}
};

// Native four-vertex colour layer: no polygon joins, miter extrusion or
// premultiplied draw-node buffer edits. Faces use standard source-over alpha.
class CubeFace:public CCLayerColor{
public:
    static CubeFace* create(){auto p=new CubeFace;if(!p->initWithColor({255,255,255,255},1,1)){delete p;return nullptr;}p->autorelease();p->setAnchorPoint({0,0});p->ignoreAnchorPointForPosition(false);p->setPosition({0,0});p->setBlendFunc({GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA});return p;}
    void setQuad(CCPoint const* corners,ccColor4F const* colours){int order[4]={0,1,3,2};for(int i=0;i<4;++i){int j=order[i];if(!std::isfinite(corners[j].x)||!std::isfinite(corners[j].y)){setVisible(false);return;}m_pSquareVertices[i]={corners[j].x,corners[j].y};m_pSquareColors[i]=colours[j];}setVisible(true);}
};
// Texture coordinates remain native; only the four rendered vertices change.
// Opposite vertices move about the centre, as with the editor's centre anchor.
class PreviewSprite:public CCSprite {
public:
    static PreviewSprite* create(char const* frame){
        auto p=new PreviewSprite;
        if(p->initWithSpriteFrameName(frame)){p->autorelease();return p;}
        delete p;return nullptr;
    }
    void warp(previewMath::Warp const& w){
        setTextureRect(getTextureRect(),isTextureRectRotated(),getContentSize());
        auto size=getContentSize();
        auto transform=[&](ccVertex3F& v){double x=v.x-size.width/2,y=v.y-size.height/2;
            v.x=float(size.width/2+x*w.x+y*w.skewX);v.y=float(size.height/2+y*w.y+x*w.skewY);};
        transform(m_sQuad.bl.vertices);transform(m_sQuad.br.vertices);
        transform(m_sQuad.tl.vertices);transform(m_sQuad.tr.vertices);
    }
};

// The palette is already clipped by its parent stencil. Avoid the native
// scroll layer's second scissor, which rounds the top edge independently.
class PaletteScrollLayer final:public ScrollLayer{
    explicit PaletteScrollLayer(CCSize size):ScrollLayer(CCRect{0,0,size.width,size.height},true,true){}
public:
    static PaletteScrollLayer* create(CCSize size){auto p=new PaletteScrollLayer(size);p->autorelease();return p;}
    void visit()override{CCNode::visit();}
};
class PreviewView:public CCNode {
    std::function<void()> collapse;
    CCNode* host=nullptr;
    CCMenu* controlsMenu=nullptr;
    // 483-pixel reference: four 102-pixel squares and five 15-pixel gaps.
    static constexpr float paletteCell=143.f*102/483,paletteGap=143.f*15/483;
    static_assert(4*paletteCell+5*paletteGap>142.999f&&4*paletteCell+5*paletteGap<143.001f);
    std::vector<CCNode*> expandedControls;
    ScrollLayer* particleList=nullptr;
    bool expanded=false;
    bool sidebar=false;
    std::vector<CCRect> sidebarControlRegions;
    std::shared_ptr<PreviewState> state;
    CCDrawNode* defaultIcon=nullptr;CCNode* cubeModeIcon=nullptr;
    CCNode* cubeFacesNode=nullptr;std::vector<CubeFace*> cubeFaces;
    std::vector<double> values;
    std::vector<double> fullValues;
    std::vector<size_t> sampledIndices;
    std::vector<bool> fullVisibility,layerVisibility;
    double restingMaxScale=1;
    std::vector<std::string> frames;
    std::map<std::string,int> frameIDs;
    std::vector<PreviewSprite*> sprites;
    std::vector<CCSprite*> handles;
    std::vector<CCMenuItemSpriteExtra*> choices;
    std::vector<CCDrawNode*> highlights;
    std::vector<CCDrawNode*> colorSwatches;
    std::vector<CCLabelBMFont*> colorLabels;
    CCRect expandedViewport{14,65,312,212},compactViewport{14,151,145,126};
    CCRect viewport{14,65,312,212},picker{343,65,145,212};
    CCNode* objects=nullptr;
    CCDrawNode* background=nullptr;
    CCDrawNode* frameDrawing=nullptr;
    CCDrawNode* previewStencil=nullptr;
    CCDrawNode* shapeDrawing=nullptr;
    CCDrawNode* gridDrawing=nullptr;
    CCDrawNode* outline=nullptr;
    Surface* touch=nullptr;
    Slider* zoomSlider=nullptr;
    TextInput* zoomInput=nullptr;
    CCLabelBMFont* zoomTitle=nullptr;
    ccColor3B zoomBGColor{};
    GLubyte zoomBGOpacity=85;
    bool recentering=false,resettingView=false;
    double rowSpacing=300;
    CCMenuItemSpriteExtra* gridButton=nullptr;
    CCMenuItemSpriteExtra* warpButton=nullptr;
    CCMenuItemSpriteExtra* scrollButton=nullptr;
    CCMenuItemSpriteExtra* collapseButton=nullptr;
    CCMenuItemSpriteExtra* resetButton=nullptr;
    CCMenuItemSpriteExtra* fitButton=nullptr;
    CCMenuItemSpriteExtra *gameplayButton=nullptr,*speedButton=nullptr;
    CCSprite* rotationHandle=nullptr;float rotationDragAngle=0,gameplayMultiplier=1;
    int gameplayIconState=-1,speedIconState=-1;
    int fitIconState=-1;
    int scrollIconState=-1;
    bool zoomFocused=false;
    int dragging=-1;
    CCPoint last{};
    float renderedUnit=1;
    float navigationMultiplier=1;
    static constexpr int columns[8]={-1,0,1,-1,1,-1,0,1};
    static constexpr int rows[8]={1,1,1,0,0,-1,-1,-1};
    CCPoint centre()const{return viewport.origin+viewport.size/2;}
    float handleHalf()const{
        // Manipulate the scale-1 reference, so a large background layer cannot
        // push all eight handles outside the clipped viewport.
        return 15*renderedUnit;
    }
    CCPoint handlePoint(int i)const{
        float x=columns[i]*handleHalf(),y=rows[i]*handleHalf();auto const& w=state->transform;
        auto v=previewMath::rotate(x*w.x+y*w.skewX,y*w.y+x*w.skewY,w.rotation);
        return warpCentre()+CCPoint{float(v[0]),float(v[1])};
    }
    CCPoint warpCentre()const{return centre()+state->navigationPan*(navigationMultiplier*gameplayMultiplier*(state->fit?1.f:state->zoom));}
    CCPoint rotationPoint()const{auto p=previewMath::rotate(0,std::min(viewport.size.height/2-12,std::max(24.f,float(handleHalf()*state->transform.y+16))),state->transform.rotation);return warpCentre()+CCPoint{float(p[0]),float(p[1])};}
    static CCClippingNode* roundedCell(float size){
        auto stencil=CCSprite::create("square02_001.png");stencil->setAnchorPoint({0,0});
        stencil->setScaleX(size/stencil->getContentSize().width);stencil->setScaleY(size/stencil->getContentSize().height);
        auto cell=CCClippingNode::create(stencil);cell->setAlphaThreshold(.05f);cell->setContentSize({size,size});return cell;
    }
    static void paletteFill(CCDrawNode* d,float size,ccColor4F color){
        CCPoint rectangle[4]={{0,0},{size,0},{size,size},{0,size}};d->drawPolygon(rectangle,4,color,0,{0,0,0,0});
    }
    static CCNode* valueGlyph(std::string const& text){auto n=CCNode::create();n->setContentSize({32,32});n->setAnchorPoint({.5f,.5f});n->ignoreAnchorPointForPosition(false);auto t=label(n,text,16,17.5f,.72f);t->limitLabelWidth(33,.72f,.25f);return n;}
    float activeZoom()const{return state->fit?state->previewZoom:state->zoom;}
    void syncZoom(){zoomTitle->setString(state->fit?"Preview\nZoom":"Editor\nCamera");zoomTitle->limitLabelWidth(52,.28f,.18f);zoomSlider->setValue(state->fit?(activeZoom()-.1f)/9.9f:(activeZoom()-.4f)/2.6f);zoomInput->setString(fmt::format("{:.2f}",activeZoom()));}
    void zoom(float value){(state->fit?state->previewZoom:state->zoom)=std::clamp(value,state->fit?.1f:.4f,state->fit?10.f:3.f);syncZoom();}
    void onZoom(CCObject*){if(!expanded)return;double value=state->fit?.1+std::clamp(zoomSlider->getValue(),0.f,1.f)*9.9:.4+std::clamp(zoomSlider->getValue(),0.f,1.f)*2.6;if(state->valueSnapping)value=snappedValue(value,.1,state->fit?.1:.4,state->fit?10.:3.,state->fit?state->defaultPreviewZoom:state->defaultCameraZoom);zoom(float(value));}
    void zoomControls(){
        bool enabled=expanded;
        if(!enabled&&zoomInput->isFocused())zoomInput->unfocus();
        zoomInput->setEnabled(enabled);zoomSlider->m_enabled=enabled;
        zoomSlider->getThumb()->setEnabled(enabled);zoomSlider->m_touchLogic->setTouchEnabled(enabled);
        syncZoom();
    }
    void rebuild(){
        objects->removeAllChildren();sprites.clear();
    }
    void collectFrames(EditorUI* ui){
        CCSpriteFrameCache::sharedSpriteFrameCache()->addSpriteFramesWithFile("GJ_ParticleSheet.plist");
        // Read the real editor palette rather than maintaining a guessed ID list.
        if(ui->m_createButtonBars)for(auto bar:CCArrayExt<EditButtonBar*>(ui->m_createButtonBars)){
            if(!bar||!bar->m_buttonArray)continue;
            for(auto item:CCArrayExt<CCObject*>(bar->m_buttonArray))if(auto create=typeinfo_cast<CreateMenuItem*>(item)){
                std::string name=create->m_spriteFileName;
                if(name.empty())if(auto f=ObjectToolbox::sharedState()->intKeyToFrame(create->m_objectID))name=f;
                if(name.starts_with("particle_")&&CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(name.c_str())&&std::find(frames.begin(),frames.end(),name)==frames.end()){frames.push_back(name);frameIDs[name]=create->m_objectID;}
            }
        }
        if(frames.empty())throw std::runtime_error("The native particle palette is unavailable.");
        if(std::find(frames.begin(),frames.end(),state->frame)==frames.end()){state->frame=frames.front();state->selected=false;}
    }
    bool setup(EditorUI* ui,CCNode* parent,std::shared_ptr<PreviewState> shared,std::vector<double> const& scales,std::function<void()> onCollapse,std::function<void()> onPlay){
        if(!CCNode::init()||scales.empty())return false;
        playAnimation=onPlay;if(playAnimation)shared->warp=false;setContentSize({500,316});host=parent;state=shared;collapse=std::move(onCollapse);setValues(scales);setRestingValues(scales);collectFrames(ui);
        if(state->legacyPreviewZoom){float base=previewMath::unit(host->getScale(),1);state->previewZoom*=float(.75*previewMath::restingFit(expandedViewport.size.width,expandedViewport.size.height,restingMaxScale,base,1,1));state->legacyPreviewZoom=false;}
        state->previewZoom=std::clamp(state->previewZoom,.1f,10.f);
        controlsMenu=CCMenu::create();controlsMenu->setPosition({0,0});controlsMenu->setAnchorPoint({0,0});
        controlsMenu->ignoreAnchorPointForPosition(false);controlsMenu->setContentSize({500,316});addChild(controlsMenu,8);
        background=CCDrawNode::create();this->addChild(background);
        frameDrawing=CCDrawNode::create();addChild(frameDrawing,6);
        touch=Surface::create();touch->setContentSize({500,316});this->addChild(touch);
        previewStencil=CCDrawNode::create();auto clip=CCClippingNode::create(previewStencil);touch->addChild(clip);
        gridDrawing=CCDrawNode::create();gridDrawing->setBlendFunc({GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA});clip->addChild(gridDrawing);
        shapeDrawing=CCDrawNode::create();clip->addChild(shapeDrawing);cubeFacesNode=CCNode::create();clip->addChild(cubeFacesNode,1);
        objects=CCNode::create();clip->addChild(objects,1);
        outline=CCDrawNode::create();clip->addChild(outline,4);
        for(int i=0;i<8;++i){
            bool corner=columns[i]&&rows[i];
            auto h=CCSprite::createWithSpriteFrameName(corner?"warpBtn_02_001.png":"warpBtn_03_001.png");
            h->setScale(.3f);if(!corner&&columns[i])h->setRotation(90);
            clip->addChild(h,5);handles.push_back(h);
        }
        rotationHandle=CCSprite::createWithSpriteFrameName("GJ_rotationControlBtn01_001.png");rotationHandle->setScale(14/std::max(rotationHandle->getContentSize().width,rotationHandle->getContentSize().height));clip->addChild(rotationHandle,6);
        touch->began=[this](CCPoint p){
            dragging=-1;if(!viewport.containsPoint(p))return false;if(sidebar)for(auto region:sidebarControlRegions)if(region.containsPoint(p))return false;
            if(state->warp){if(handleHalf()<.25f)return false;float nearest=11;for(int i=0;i<8;++i){float distance=(p-handlePoint(i)).getLength();if(distance<nearest){nearest=distance;dragging=i;}}
                if((p-rotationPoint()).getLength()<11){dragging=9;auto v=p-warpCentre();rotationDragAngle=std::atan2(v.y,v.x);}
                if(dragging<0)return false;
            }else {dragging=8;recentering=false;resettingView=false;}
            last=p;return true;
        };
        touch->moved=[this](CCPoint p){if(dragging<0)return;auto delta=p-last;last=p;
            if(state->warp&&dragging==9){auto v=p-warpCentre();if(v.getLength()>2){float angle=std::atan2(v.y,v.x);state->transform.rotation=std::remainder(state->transform.rotation-std::remainder(double(angle-rotationDragAngle),6.28318530718)*180/3.14159265359,360.);rotationDragAngle=angle;}}
            else if(state->warp&&dragging<8){auto d=previewMath::rotate(delta.x,delta.y,-state->transform.rotation);state->transform.drag(columns[dragging],rows[dragging],d[0],d[1],handleHalf());}
            else if(!state->warp&&renderedUnit>1e-6f){state->target=state->target+delta*.9f/renderedUnit;}
        };
        touch->ended=[this]{dragging=-1;};
        touch->setMouseEnabled(true);touch->wheel=[this](float amount,CCPoint p){if(!viewport.containsPoint(p)||!CCDirector::sharedDirector()->getKeyboardDispatcher()->getAltKeyPressed())return false;
            float old=state->fit?state->previewZoom:state->navigation;if(state->fit)zoom(std::clamp(old*std::exp(-amount*.002f),.1f,10.f));else state->navigation=std::clamp(old*std::exp(-amount*.002f),.02f,50.f);float ratio=(state->fit?state->previewZoom:state->navigation)/old;auto cursor=(p-centre())/(navigationMultiplier*gameplayMultiplier*(state->fit?1.f:state->zoom));state->navigationPan=cursor-(cursor-state->navigationPan)*ratio;return true;};
        zoomTitle=label(this,"Camera Zoom",18,42,.28f);zoomTitle->setAnchorPoint({0,.5f});
        zoomTitle->setPosition({14,46});zoomTitle->setAnchorPoint({0,.5f});
        auto referenceSlider=Slider::create(this,menu_selector(PreviewView::onZoom),.55f);
        float trackLength=referenceSlider->m_groove->getScaledContentSize().width*.9f;
        float trackLeft=14,trackRight=108.666667f;
        zoomSlider=sizedSlider(this,menu_selector(PreviewView::onZoom),trackRight-trackLeft);zoomSlider->setLiveDragging(true);
        placeSlider(this,zoomSlider,{(trackLeft+trackRight)/2,22},.9f,8);
        zoomInput=TextInput::create(56,"Zoom");zoomInput->setScale(.7f);zoomInput->setPosition({trackRight-zoomInput->getScaledContentSize().width/2,46});
        zoomInput->setCommonFilter(CommonFilter::Float);zoomInput->setFontScale(.5f);this->addChild(zoomInput,8);
        zoomBGColor=zoomInput->getBGSprite()->getColor();zoomBGOpacity=zoomInput->getBGSprite()->getOpacity();
        zoomInput->setCallback([this](std::string const&s){if(!expanded)return;try{size_t pos;float value=std::stof(s,&pos);if(pos==s.size()&&std::isfinite(value)&&value>=(state->fit?.1f:.4f)&&value<=(state->fit?10.f:3.f)){(state->fit?state->previewZoom:state->zoom)=value;zoomSlider->setValue(state->fit?(value-.1f)/9.9f:(value-.4f)/2.6f);}}catch(...){}});
        syncZoom();
        // Action controls continue to the right of the slider and value box.
        fitButton=blankButton(controlsMenu,previewMath::expandedButtonX(0),34,[this]{state->fit=!state->fit;dragging=-1;zoomControls();});
        warpButton=blankButton(controlsMenu,previewMath::expandedButtonX(5),34,[this]{if(playAnimation)playAnimation();else state->warp=!state->warp;dragging=-1;});
        scrollButton=blankButton(controlsMenu,previewMath::expandedButtonX(4),34,[this]{state->warp=false;state->scrolling=!state->scrolling;dragging=-1;if(!state->scrolling&&renderedUnit>1e-6f){
            double px=state->view.x*.6+state->navigationPan.x*navigationMultiplier*(state->fit?1.f:state->zoom)/renderedUnit;
            double py=state->view.y*.6+state->navigationPan.y*navigationMultiplier*(state->fit?1.f:state->zoom)/renderedUnit;
            state->singleAnchor=CCPoint{float(previewMath::nearestCluster(std::fmod(state->travelDistance,previewMath::spacing),px,previewMath::spacing)),float(previewMath::nearestCluster(0,py,rowSpacing))};
            state->target=state->singleAnchor*(-1.f/.6f);recentering=true;
        }});
        resetButton=blankButton(controlsMenu,previewMath::expandedButtonX(6),34,[this]{if(state->warp){state->transform=previewMath::Warp{};dragging=-1;}else resetView();});
        collapseButton=blankButton(controlsMenu,previewMath::expandedButtonX(8),34,[this]{if(collapse)collapse();});
        blankButton(controlsMenu,previewMath::expandedButtonX(7),34,[this]{if(switchWindow)switchWindow();})->setID("parralen-tip:Switch to curve");
        gridButton=blankButton(controlsMenu,previewMath::expandedButtonX(2),34,[this]{state->grid=!state->grid;});putButtonIcon(gridButton,buttonGlyph(ButtonIcon::Grid));gridButton->setID("parralen-tip:Preview grid");
        gameplayButton=blankButton(controlsMenu,previewMath::expandedButtonX(1),34,[this]{if(!state->fit){state->gameplay=!state->gameplay;dragging=-1;}});
        speedButton=blankButton(controlsMenu,previewMath::expandedButtonX(3),34,[this]{if(state->scrolling&&!state->warp)state->speedIndex=(state->speedIndex+1)%5;});
        for(auto [node,text]:std::vector<std::pair<CCNode*,std::string>>{{fitButton,"Preview Zoom / Editor Camera"},{warpButton,playAnimation?"Play Animation":"Warp"},{scrollButton,"Side-scrolling preview"},{resetButton,"Reset view"},{collapseButton,"Collapse preview"},{zoomSlider,"Camera Zoom"}})node->setID("parralen-tip:"+text);
        constexpr float cellSize=paletteCell,gap=paletteGap,pitch=cellSize+gap;
        constexpr float headerBottom=276-gap-cellSize,listBottom=66+gap,listTop=headerBottom-gap,listHeight=listTop-listBottom;
        auto pickerClip=roundedClip({344,66,143,210},6);this->addChild(pickerClip,5);
        auto scrollStencil=CCLayerColor::create({255,255,255,255},143,listHeight);scrollStencil->setPosition({344,listBottom});auto scrollClip=CCClippingNode::create(scrollStencil);pickerClip->addChild(scrollClip);
        auto list=PaletteScrollLayer::create({143,listHeight});list->setAnchorPoint({0,0});particleList=list;list->m_scrollLimitTop=0;list->m_scrollLimitBottom=0;list->m_peekLimitTop=0;list->m_peekLimitBottom=0;list->setPosition({344,listBottom});scrollClip->addChild(list);
        float height=std::max(listHeight,float((frames.size()+3)/4)*pitch-gap);list->m_contentLayer->setContentSize({143,height});
        // GenericContentLayer culls direct children using their full bounds.
        // A default screen-sized menu disappears when tall content scrolls up.
        auto menu=CCMenu::create();menu->setAnchorPoint({0,0});menu->ignoreAnchorPointForPosition(false);
        menu->setContentSize({143,height});menu->setPosition({0,0});list->m_contentLayer->addChild(menu);
        for(size_t i=0;i<frames.size();++i){
            auto cell=roundedCell(cellSize);cell->setContentSize({cellSize,cellSize});
            auto background=CCDrawNode::create();paletteFill(background,cellSize,{.48f,.24f,.12f,1});cell->addChild(background);
            auto highlight=CCDrawNode::create();roundedShape(highlight,{1,1,cellSize-2,cellSize-2},4,{0,0,0,0},{.4f,1,.2f,1},.7f);cell->addChild(highlight,2);highlights.push_back(highlight);
            auto icon=CCSprite::createWithSpriteFrameName(frames[i].c_str());auto size=icon->getContentSize();icon->setScale(23/std::max(size.width,size.height));icon->setPosition({cellSize/2,cellSize/2});cell->addChild(icon);
            auto choice=CCMenuItemExt::createSpriteExtra(cell,[this,i](auto){state->frame=frames[i];state->selected=true;state->cube=false;rebuild();});
            choice->setPosition({gap+cellSize/2+float(i%4)*pitch,height-cellSize/2-float(i/4)*pitch});menu->addChild(choice);choices.push_back(choice);
        }
        auto header=CCMenu::create();header->setPosition({344,headerBottom});header->setContentSize({143,36});header->setAnchorPoint({0,0});header->ignoreAnchorPointForPosition(false);pickerClip->addChild(header,10);
        for(int i=0;i<3;++i){auto cell=roundedCell(cellSize);cell->setContentSize({cellSize,cellSize});
            auto swatch=CCDrawNode::create();cell->addChild(swatch);colorSwatches.push_back(swatch);

            auto text=label(cell,i==0?"C1":i==1?"C2":"BG",cellSize/2,cellSize/2,.375f);axisFontFillOnly(text);text->setOpacity(89);colorLabels.push_back(text);
            auto item=CCMenuItemExt::createSpriteExtra(cell,[this,i,swatch](auto){auto color=i==0?state->color1:i==1?state->color2:state->background;auto popup=ColorPickPopup::create(color);popup->setCallback([this,i,swatch](ccColor4B const& c){ccColor3B value{c.r,c.g,c.b};if(i==0)state->color1=value;else if(i==1)state->color2=value;else state->background=value;});popup->show();});item->setPosition({gap+cellSize/2+i*pitch,cellSize/2});header->addChild(item);
        }
        auto factory=roundedCell(cellSize);factory->setContentSize({cellSize,cellSize});auto factoryInk=CCDrawNode::create();
        paletteFill(factoryInk,cellSize,{.48f,.24f,.12f,1});
        factory->addChild(factoryInk);defaultIcon=CCDrawNode::create();roundedShape(defaultIcon,{3,3,cellSize-6,cellSize-6},3,{0,0,0,0},{.30f,.14f,.07f,1},1);defaultIcon->drawSegment({5,cellSize-5},{cellSize-5,5},.6f,{.30f,.14f,.07f,1});factory->addChild(defaultIcon);
        auto image=new CCImage;std::vector<unsigned char> bytes(std::begin(cubeIcon::png),std::end(cubeIcon::png));bool decoded=image->initWithImageData(bytes.data(),int(bytes.size()),CCImage::kFmtPng);auto texture=new CCTexture2D;
        if(decoded&&texture->initWithImage(image)){
            int iw=image->getWidth(),ih=image->getHeight(),minX=iw,minY=ih,maxX=0,maxY=0;auto pixels=image->getData();
            for(int y=0;y<ih;++y)for(int x=0;x<iw;++x)if(pixels[(y*iw+x)*4+3]>12){minX=std::min(minX,x);maxX=std::max(maxX,x);minY=std::min(minY,y);maxY=std::max(maxY,y);}
            auto stencil=CCSprite::createWithTexture(texture);auto content=stencil->getContentSize();auto fit=previewMath::fitAlphaIcon(content.width,content.height,iw,ih,minX,minY,maxX,maxY,cellSize,3);stencil->setAnchorPoint({0,0});stencil->setScaleX(float(fit[0]));stencil->setScaleY(float(fit[1]));stencil->setPosition({float(fit[2]),float(fit[3])});
            auto mask=CCClippingNode::create(stencil);mask->setContentSize({cellSize,cellSize});mask->setAnchorPoint({0,0});mask->setPosition({0,0});mask->setAlphaThreshold(.05f);auto ink=CCLayerColor::create({77,36,18,255},cellSize,cellSize);ink->setAnchorPoint({0,0});ink->setPosition({0,0});mask->addChild(ink);cubeModeIcon=mask;factory->addChild(mask);
        }texture->release();image->release();
        auto factoryChoice=CCMenuItemExt::createSpriteExtra(factory,[this](auto){state->cube=!state->cube;state->selected=false;rebuild();});
        factoryChoice->setPosition({gap+cellSize/2+3*pitch,cellSize/2});header->addChild(factoryChoice);
        list->setStealingTouches(true);list->setCancelTouchLimit(5);
        list->scrollToTop();
        log::info("Parallen expanded palette: {} frames, content {:.0f} x {:.0f}, menu visible {}",frames.size(),menu->getContentSize().width,menu->getContentSize().height,menu->isVisible());
        expandedControls={zoomTitle,zoomSlider,zoomInput,controlsMenu,pickerClip};
        setExpanded(false);return true;
    }
public:
    std::function<void()> switchWindow,playAnimation;
    bool isExpanded()const{return expanded;}
    void setSidebarControlRegions(std::vector<CCRect> regions){sidebarControlRegions=std::move(regions);}
    int selectedObjectID()const{return state->selected&&frameIDs.contains(state->frame)?frameIDs.at(state->frame):211;}
    double selectedObjectScale()const{if(!state->selected)return 1;auto object=GameObject::createWithKey(selectedObjectID());if(!object)return 1;auto size=object->getContentSize();return 30./std::max(1.f,std::max(size.width,size.height));}

    void update(float dt)override{
        if(values.empty())return;
        for(auto face:cubeFaces)face->setVisible(false);
        dt=std::clamp(dt,0.f,.1f);
        bool focused=zoomInput->isFocused();
        if(zoomFocused&&!focused)syncZoom();zoomFocused=focused;
        background->clear();roundedShape(background,viewport,7,{state->background.r/255.f,state->background.g/255.f,state->background.b/255.f,1});
        frameDrawing->clear();roundedShape(frameDrawing,viewport,7,{0,0,0,0},{130/255.f,64/255.f,32/255.f,1},1);
        if(expanded)roundedShape(background,picker,7,{161/255.f,88/255.f,44/255.f,1},{130/255.f,64/255.f,32/255.f,1},1);
        previewStencil->clear();roundedShape(previewStencil,viewport,7,{1,1,1,1});
        if(particleList&&!particleList->m_touchDown){float bottom=particleList->getContentSize().height-particleList->m_contentLayer->getContentSize().height;float y=particleList->m_contentLayer->getPositionY();particleList->m_contentLayer->setPositionY(std::clamp(y,std::min(0.f,bottom),0.f));}
        if(resettingView){float decay=std::exp(-dt*10);state->navigationPan=state->navigationPan*decay;state->navigation=1+(state->navigation-1)*decay;if(state->view.getLength()<.01f&&state->navigationPan.getLength()<.01f&&std::abs(state->navigation-1)<.001f){state->view=state->target=state->navigationPan=CCPoint{0,0};state->navigation=1;resettingView=false;}}
        if(recentering){state->navigationPan=state->navigationPan*std::exp(-dt*12);if(state->navigationPan.getLength()<.001f){state->navigationPan=CCPoint{0,0};recentering=false;}}
        if(!state->warp)state->view=state->view+(state->target-state->view)*(1-std::exp(-dt*12));
        if(fitIconState!=int(state->fit)){putButtonIcon(fitButton,buttonGlyph(state->fit?ButtonIcon::Fit:ButtonIcon::EditorZoom));fitIconState=int(state->fit);}
        bool scrolling=state->scrolling&&!state->warp&&!state->cube;if(scrollIconState!=int(scrolling)){putButtonIcon(scrollButton,buttonGlyph(scrolling?ButtonIcon::Pause:ButtonIcon::DoubleArrow));scrollIconState=int(scrolling);}
        if(gameplayIconState!=int(state->gameplay)){if(state->gameplay){auto icon=buttonGlyph(ButtonIcon::Expand);icon->setRotation(45);putButtonIcon(gameplayButton,icon);}else putButtonIcon(gameplayButton,valueGlyph("1:1"));gameplayIconState=int(state->gameplay);}
        if(speedIconState!=state->speedIndex){putButtonIcon(speedButton,valueGlyph(previewMath::speedLabel(state->speedIndex)));speedIconState=state->speedIndex;}
        speedButton->setEnabled(scrolling);toggleOpacity(speedButton,scrolling);
        gameplayButton->setEnabled(!state->fit);toggleOpacity(gameplayButton,!state->fit);
        toggleOpacity(gridButton,state->grid);toggleOpacity(fitButton,true);toggleOpacity(warpButton,playAnimation||state->warp);toggleOpacity(scrollButton,true);
        for(size_t i=0;i<choices.size();++i){highlights[i]->setVisible(false);auto box=choices[i]->boundingBox();float y=box.origin.y+particleList->m_contentLayer->getPositionY();choices[i]->setVisible(y<particleList->getContentSize().height&&y+box.size.height>0);}
        if(colorSwatches.size()==3)for(int i=0;i<3;++i){auto c=i==0?state->color1:i==1?state->color2:state->background;colorSwatches[i]->clear();paletteFill(colorSwatches[i],paletteCell,{c.r/255.f,c.g/255.f,c.b/255.f,1});GLubyte ink=previewMath::darkGrid(c.r,c.g,c.b)?0:255;colorLabels[i]->setColor({ink,ink,ink});}

        if(defaultIcon)defaultIcon->setVisible(!state->cube);if(cubeModeIcon)cubeModeIcon->setVisible(state->cube);
        bool stream=state->scrolling&&!state->warp&&!state->cube;
        static std::vector<double> const unitLayer{1.};
        auto const& shownValues=state->warp?unitLayer:values;
        float baseUnit=float(previewMath::unit(host->getScale(),1));
        float cameraUnit=float(previewMath::editorUnit(host->getScale(),state->fit?state->previewZoom:state->zoom));auto pan=state->warp?CCPoint{0,0}:state->view*.6f;
        auto const& transform=state->transform;
        // Fit only one centred resting cluster. Pan, stream travel, duplicate
        // positions and interpolated Edit playback scales never enter its bounds.
        float displayScale=1;
        // Navigation is a uniform scene transform, independent of simulated
        // depth and the Camera Zoom control. Compact mode scales the scene.
        navigationMultiplier=float(previewMath::previewHeightScale(viewport.size.height,expandedViewport.size.height));
        displayScale*=(state->fit?1.f:state->navigation)*navigationMultiplier;
        gameplayMultiplier=state->gameplay?float(previewMath::gameplayFit(expandedViewport.size.height,host->getScale(),CCDirector::sharedDirector()->getWinSize().height)):1.f;
        displayScale*=gameplayMultiplier;
        renderedUnit=cameraUnit*displayScale;
        float navigationUnit=navigationMultiplier*gameplayMultiplier*(state->fit?1.f:state->zoom);
        state->travelDistance=previewMath::travel(state->travelDistance,dt*previewMath::speedMultiplier(state->speedIndex),state->scrolling&&!state->cube,state->warp);
        if(renderedUnit<=1e-6f){gridDrawing->clear();shapeDrawing->clear();outline->clear();for(auto sprite:sprites)sprite->setVisible(false);for(auto handle:handles)handle->setVisible(false);return;}
        // Define the lattice once in resting world space, independent of either zoom mode.
        rowSpacing=previewMath::spacing;
        gridDrawing->clear();if(state->grid&&renderedUnit>0){
            // Keep every 30-unit line at normal zoom levels. Thin only at
            // subpixel spacing, and centre the coarser cells on the same origin.
            float worldStep=30,step=worldStep*renderedUnit;while(step<.5f){step*=2;worldStep*=2;}
            CCPoint origin=centre()+state->navigationPan*navigationUnit+(pan+CCPoint{worldStep/2,worldStep/2})*renderedUnit;
            if(stream)origin.x-=float(std::fmod(state->travelDistance,worldStep))*renderedUnit;else if(!state->warp)origin=origin+state->singleAnchor*renderedUnit;
            float x=viewport.getMinX()+std::fmod(std::fmod(origin.x-viewport.getMinX(),step)+step,step),y=viewport.getMinY()+std::fmod(std::fmod(origin.y-viewport.getMinY(),step)+step,step);
            float ink=previewMath::darkGrid(state->background.r,state->background.g,state->background.b)?0.f:1.f;
            for(;x<=viewport.getMaxX();x+=step)gridDrawing->drawSegment({x,viewport.getMinY()},{x,viewport.getMaxY()},.3f,{ink,ink,ink,.05f});
            for(;y<=viewport.getMaxY();y+=step)gridDrawing->drawSegment({viewport.getMinX(),y},{viewport.getMaxX(),y},.3f,{ink,ink,ink,.05f});}
        double angle=transform.rotation*3.141592653589793/180,c=std::abs(std::cos(angle)),r=std::abs(std::sin(angle));
        double extentX=c*(std::abs(transform.x)+std::abs(transform.skewX))+r*(std::abs(transform.y)+std::abs(transform.skewY));
        double extentY=r*(std::abs(transform.x)+std::abs(transform.skewX))+c*(std::abs(transform.y)+std::abs(transform.skewY));
        struct Item {int layer;double position;double vertical=0;};std::vector<Item> items;
        const size_t layerBudget=std::max<size_t>(1,previewMath::maxPreviewItems/std::max<size_t>(1,shownValues.size()));
        // A continuous world-space lattice supplies as many clusters as each
        // depth layer needs. Extremely dense grids are sampled within a shared
        // preview budget; this never changes generated level objects.
        for(int layer=int(shownValues.size())-1;layer>=0;--layer){
            if(state->cube&&!state->warp)break;
            double scale=shownValues[layer];
            if(!state->warp&&layer<int(layerVisibility.size())&&!layerVisibility[layer])continue;
            if(30*scale*renderedUnit<.25)continue; // Subpixel shapes have no resolvable handles or detail.
            if(!stream){items.push_back({layer,state->warp?0:state->singleAnchor.x*scale,state->warp?0:state->singleAnchor.y*scale});continue;}
            double panX=previewMath::dragOffset(scale,pan.x,renderedUnit)+state->navigationPan.x*navigationUnit*scale;
            double extent=15*scale*extentX*renderedUnit;
            auto copies=previewMath::visibleCopies(state->travelDistance,scale,renderedUnit,viewport.size.width/2,panX,extent);
            double yPan=previewMath::dragOffset(scale,pan.y,renderedUnit)+state->navigationPan.y*navigationUnit*scale;
            double yExtent=15*scale*extentY*renderedUnit;
            double rowStride=std::max(1.,std::ceil(1/(rowSpacing*scale*renderedUnit)));
            double rowStep=rowSpacing*scale*renderedUnit*rowStride;
            int firstRow=previewMath::boundedIndex(std::ceil((-viewport.size.height/2-yExtent-yPan)/rowStep));
            int lastRow=previewMath::boundedIndex(std::floor((viewport.size.height/2+yExtent-yPan)/rowStep));
            for(auto [copy,row]:previewMath::boundedCells(copies.first,copies.last,firstRow,lastRow,layerBudget))
                items.push_back({layer,previewMath::clusterPosition({copy*previewMath::spacing*copies.stride,copies.phase},scale),previewMath::clusterPosition({row*rowSpacing*rowStride,0},scale)});
        }
        if(!state->flipZ)std::reverse(items.begin(),items.end());
        size_t needed=state->selected?items.size():0;
        while(sprites.size()<needed){auto sprite=PreviewSprite::create(state->frame.c_str());objects->addChild(sprite);sprites.push_back(sprite);}
        for(size_t i=needed;i<sprites.size();++i)sprites[i]->setVisible(false);
        size_t index=0;shapeDrawing->clear();
        // Draw back layers first, so large opaque particle shapes cannot hide
        // every smaller layer. Zoom sizes and offsets about the PW centre.
        for(auto const& item:items){
            int layer=item.layer;float scale=float(shownValues[layer]);
            CCPoint offset={float(previewMath::dragOffset(scale,pan.x,cameraUnit)),
                float(previewMath::dragOffset(scale,pan.y,cameraUnit))};
            CCPoint position=centre()+state->navigationPan*(navigationUnit*(stream?scale:1.f))+offset*displayScale+CCPoint{float(item.position)*renderedUnit,float(item.vertical)*renderedUnit};
            int colourIndex=state->warp?0:int(sampledIndices[layer]),colourCount=state->warp?1:int(fullValues.size());
            auto rgb=layerRGB({double(state->color1.r),double(state->color1.g),double(state->color1.b)},{double(state->color2.r),double(state->color2.g),double(state->color2.b)},colourIndex,colourCount);
            ccColor3B color=state->warp?ccColor3B{102,255,51}:ccColor3B{GLubyte(rgb.r),GLubyte(rgb.g),GLubyte(rgb.b)};
            if(state->selected){auto sprite=sprites[index++];sprite->setZOrder(int(index));sprite->setVisible(true);auto size=sprite->getContentSize();
                sprite->setScale(30*scale*renderedUnit/std::max(size.width,size.height));sprite->setPosition(position);
                sprite->setColor(color);sprite->setOpacity(184);sprite->warp(state->transform);sprite->setRotation(float(state->transform.rotation));
            }else{
                float half=15*scale*renderedUnit;CCPoint corners[4];int xs[4]={-1,1,1,-1},ys[4]={-1,-1,1,1};auto const& w=state->transform;
                for(int i=0;i<4;++i){auto v=previewMath::rotate(half*(xs[i]*w.x+ys[i]*w.skewX),half*(ys[i]*w.y+xs[i]*w.skewY),w.rotation);corners[i]=position+CCPoint{float(v[0]),float(v[1])};}
                shapeDrawing->drawPolygon(corners,4,{0,0,0,0},.5f,{color.r/255.f,color.g/255.f,color.b/255.f,.85f});
            }
        }
        if(state->cube&&!state->warp&&!fullValues.empty()){
            int back=state->cubeLayer;if(back<0||back>=int(fullValues.size())){back=0;for(int i=1;i<int(fullValues.size());++i)if(std::abs(fullValues[i]-1)<std::abs(fullValues[back]-1))back=i;}
            auto pair=previewMath::cubeLayerPair(back,int(fullValues.size()));back=pair[0];int front=pair[1];CCPoint faces[2][4];bool visible[2]{};
            for(int face=0;face<2;++face){int layer=face?front:back;visible[face]=layer>=int(fullVisibility.size())||fullVisibility[layer];double scale=fullValues[layer];
                CCPoint position=centre()+state->navigationPan*navigationUnit+(pan+state->singleAnchor)*(float(scale)*renderedUnit);float half=float(15*scale*renderedUnit);
                int xs[4]={-1,1,1,-1},ys[4]={-1,-1,1,1};for(int i=0;i<4;++i){auto v=previewMath::rotate(half*(xs[i]*transform.x+ys[i]*transform.skewX),half*(ys[i]*transform.y+xs[i]*transform.skewY),transform.rotation);faces[face][i]=position+CCPoint{float(v[0]),float(v[1])};}

            }
            size_t faceIndex=0;
            auto quad=[&](CCPoint const* corners,ccColor4F const* colours){while(cubeFaces.size()<=faceIndex){auto layer=CubeFace::create();cubeFacesNode->addChild(layer);cubeFaces.push_back(layer);}auto layer=cubeFaces[faceIndex];layer->setZOrder(int(faceIndex++));layer->setQuad(corners,colours);};
            auto colour=[&](bool front,float alpha){auto c=front?state->color1:state->color2;return ccColor4F{c.r/255.f,c.g/255.f,c.b/255.f,alpha};};
            auto edge=[&](CCPoint a,CCPoint b,ccColor4F start,ccColor4F end){auto geometry=previewMath::edgeQuad(a.x,a.y,b.x,b.y,1.f);if(!geometry)return;CCPoint points[4];for(int i=0;i<4;++i)points[i]=CCPoint{float((*geometry)[i][0]),float((*geometry)[i][1])};ccColor4F colours[4]={start,start,end,end};quad(points,colours);};
            auto face=[&](int which){ccColor4F col=colour(which!=0,.75f),colours[4]={col,col,col,col};quad(faces[which],colours);};
            auto faceEdges=[&](int which){for(int i=0;i<4;++i)edge(faces[which][i],faces[which][(i+1)%4],colour(which!=0,1),colour(which!=0,1));};
            // Explicit painter order: back face, back edges, sides, side edges,
            // front face, front edges. Each emitted quad gets that exact Z order.
            if(visible[0]){face(0);faceEdges(0);}
            if(front!=back&&visible[0]&&visible[1]){
                previewMath::Quad2 backQuad,frontQuad;for(int i=0;i<4;++i){backQuad[i]={faces[0][i].x,faces[0][i].y};frontQuad[i]={faces[1][i].x,faces[1][i].y};}
                auto facing=previewMath::cubeSideFacing(backQuad,frontQuad);
                // Back-facing sides and their hidden edges first. Recompute
                // projected winding every frame, including drag/warp/rotation.
                auto nearColour = state->color1;
                auto farColour = state->color2;
                int difference = std::max({std::abs(nearColour.r-farColour.r), std::abs(nearColour.g-farColour.g), std::abs(nearColour.b-farColour.b)});
                const int steps = std::clamp((difference+15)/16, 1, 16);
                std::array<ccColor4F,17> shades;
                for (int i=0; i<=steps; ++i) {
                    auto c = gradientRGB({double(farColour.r),double(farColour.g),double(farColour.b)},
                        {double(nearColour.r),double(nearColour.g),double(nearColour.b)}, double(i)/steps);
                    shades[i] = {float(c.r/255),float(c.g/255),float(c.b/255),.75f};
                }
                auto alongDepth = [&](int corner,int step) {
                    return faces[0][corner] + (faces[1][corner]-faces[0][corner])*(float(step)/steps);
                };
                for(bool cameraFacing:{false,true}){
                    for (int i=0; i<4; ++i) if (facing[i]==cameraFacing) {
                        const int j=(i+1)%4;
                        for (int s=0; s<steps; ++s) {
                            CCPoint side[4]={alongDepth(i,s),alongDepth(j,s),alongDepth(j,s+1),alongDepth(i,s+1)};
                            ccColor4F colours[4]={shades[s],shades[s],shades[s+1],shades[s+1]};
                            quad(side,colours);
                        }
                    }
                    for (int i=0; i<4; ++i) if ((facing[i]||facing[(i+3)%4])==cameraFacing) {
                        for (int s=0; s<steps; ++s) {
                            auto start=shades[s], end=shades[s+1];
                            start.a=end.a=1;
                            edge(alongDepth(i,s),alongDepth(i,s+1),start,end);
                        }
                    }
                }
            }
            if(front!=back&&visible[1]){face(1);faceEdges(1);}

        }
        outline->clear();for(int i=0;i<8;++i){handles[i]->setVisible(state->warp&&handleHalf()>=.25f);handles[i]->setPosition(handlePoint(i));}
        rotationHandle->setVisible(state->warp&&handleHalf()>=.25f);rotationHandle->setPosition(rotationPoint());rotationHandle->setRotation(float(state->transform.rotation));
        if(state->warp){int corners[4]={0,2,7,5};for(int i=0;i<4;++i)outline->drawSegment(handlePoint(corners[i]),handlePoint(corners[(i+1)%4]),.25f,{1,1,1,.6f});}
    }
public:
    void setSelectedLayer(int index){if(index>=0&&index<int(fullValues.size()))state->cubeLayer=index;}
    void setVisibleLayers(std::vector<bool> const& visibility){
        fullVisibility=visibility;layerVisibility.clear();for(auto index:sampledIndices)layerVisibility.push_back(index>=fullVisibility.size()||fullVisibility[index]);
    }
    void setRestingValues(std::vector<double> const& scales){restingMaxScale=1;for(size_t i=0;i<scales.size();++i)if(i>=fullVisibility.size()||fullVisibility[i])restingMaxScale=std::max(restingMaxScale,scales[i]);}
    void resetView(){dragging=-1;recentering=false;if(!state->scrolling)state->view=state->view+state->singleAnchor*(1.f/.6f);state->singleAnchor=CCPoint{0,0};state->target=CCPoint{0,0};resettingView=true;}
    void setValues(std::vector<double> const& scales){
        if(scales==fullValues)return;fullValues=scales;sampledIndices.clear();
        if(scales.size()>250){for(size_t i=0;i<249;++i)sampledIndices.push_back(i*(scales.size()-1)/248);auto unit=std::find(scales.begin(),scales.end(),1.);if(unit!=scales.end())sampledIndices.push_back(size_t(unit-scales.begin()));std::sort(sampledIndices.begin(),sampledIndices.end());sampledIndices.erase(std::unique(sampledIndices.begin(),sampledIndices.end()),sampledIndices.end());}
        else for(size_t i=0;i<scales.size();++i)sampledIndices.push_back(i);
        values.clear();for(auto index:sampledIndices)values.push_back(scales[index]);setVisibleLayers(fullVisibility);
    }
    void setExpanded(bool value){
        sidebar=false;
        expanded=value;dragging=-1;viewport=value?expandedViewport:compactViewport;
        if(!value)state->warp=false;
        for(auto control:expandedControls)control->setVisible(value);
        if(!value&&zoomInput->isFocused())zoomInput->unfocus();
        zoomControls();
        particleList->setTouchEnabled(value);particleList->enableScrollWheel(value);update(0);
    }
    void setSidebar(bool value){sidebar=value;if(value){setExpanded(false);sidebar=true;viewport={343,65,145,212};}else viewport=expanded?expandedViewport:compactViewport;update(0);}
    void refreshControls(){syncZoom();zoomControls();rebuild();}
    ~PreviewView()=default;
    static PreviewView* create(EditorUI* ui,CCNode* host,std::shared_ptr<PreviewState> state,std::vector<double> const& scales,std::function<void()> collapse,std::function<void()> play={}){
        auto p=new PreviewView;try{if(p->setup(ui,host,state,scales,std::move(collapse),std::move(play))){p->autorelease();return p;}}catch(std::exception const&e){FLAlertLayer::create("Preview",e.what(),"OK")->show();}delete p;return nullptr;
    }
};




