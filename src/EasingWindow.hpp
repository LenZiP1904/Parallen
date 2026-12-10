#pragma once

// Included inside namespace parralen after the common native UI helpers.
class EasingWindow:public Popup{
    Config config,defaults;
    bool snapping=true;
    std::function<void(Config const&)> commit;
    std::vector<CCLabelBMFont*> names;
    std::vector<CCNode*> probes,markers;
    std::vector<Ref<CCActionInterval>> actions;
    TextInput *duration=nullptr,*rate=nullptr;
    float elapsed=0;bool durationFocused=false;
    static constexpr char const* titles[19]={"None","Ease In Out","Ease In","Ease Out","Elastic In Out","Elastic In","Elastic Out","Bounce In Out","Bounce In","Bounce Out","Exponential In Out","Exponential In","Exponential Out","Sine In Out","Sine In","Sine Out","Back In Out","Back In","Back Out"};
    bool read(){
        try{
            auto numberInput=[](TextInput* input){auto s=input->getString();size_t end;double v=std::stod(s,&end);if(end!=s.size()||!std::isfinite(v))throw std::runtime_error("Invalid number");return v;};
            auto next=config;next.fade=numberInput(duration);next.rate=numberInput(rate);validate(next);config=next;return true;
        }catch(...){return false;}
    }
    void restart(){
        elapsed=0;actions.clear();
        for(int i=0;i<19;++i){
            probes[i]->setPosition({0,0});
            Ref<CCActionInterval> action=GameToolbox::getEasedAction(CCMoveTo::create(1,{1,0}),i,(float)config.rate);
            action->startWithTarget(probes[i]);actions.push_back(action);
        }
    }
    void select(int i){config.easing=i;for(int j=0;j<19;++j)names[j]->setColor(j==i?ccColor3B{80,255,60}:ccColor3B{255,255,255});}
    void onSlider(CCObject* sender){
        auto thumb=static_cast<SliderThumb*>(sender);float v=std::clamp(thumb->getValue(),0.f,1.f);
        bool time=thumb->getTag()==1;double value=time?v*5:.1+v*4.9;if(snapping)value=snappedValue(value,.1,time?0:.1,5,time?defaults.fade:defaults.rate);if(time)duration->setString(fmt::format("{:.2f}",value));else rate->setString(number(value));if(auto logic=typeinfo_cast<SliderTouchLogic*>(thumb->getParent());logic&&logic->m_slider)logic->m_slider->setValue(float(time?value/5:(value-.1)/4.9));
        if(read())restart();
    }
    bool setup(Config const& initial,std::function<void(Config const&)> callback){
        if(!Popup::init(450,342))return false;config=initial;commit=callback;fit(this,m_mainLayer,450,342);
        for(int i=0;i<19;++i){
            float x=23+(i%4)*108,y=285-(i/4)*44;
            auto cell=CCNode::create();cell->setContentSize({98,39});
            auto bg=NineSlice::create("square02_001.png");bg->setContentSize({96,27});bg->setPosition({49,14});bg->setColor({0,0,0});bg->setOpacity(70);cell->addChild(bg);
            auto title=label(cell,titles[i],49,36,.3f);title->limitLabelWidth(100,.3f,.16f);names.push_back(title);
            auto marker=CCDrawNode::create();CCPoint square[4]={{-4,-4},{4,-4},{4,4},{-4,4}};marker->drawPolygon(square,4,{1,1,1,1},.5f,{1,1,1,1});cell->addChild(marker);markers.push_back(marker);
            auto probe=CCNode::create();m_mainLayer->addChild(probe);probes.push_back(probe);
            auto b=CCMenuItemExt::createSpriteExtra(cell,[this,i](auto){select(i);});b->setPosition({x+49,y});m_buttonMenu->addChild(b);
        }
        iconButton(m_buttonMenu,"GJ_resetBtn_001.png",394,112,.65f,[this]{if(read())restart();});
        label(m_mainLayer,"Duration",62,73,.37f,"goldFont.fnt");
        label(m_mainLayer,"Ease Rate",328,73,.37f,"goldFont.fnt");
        duration=TextInput::create(58,"");duration->setPosition({142,73});duration->setString(fmt::format("{:.2f}",config.fade));duration->setCommonFilter(CommonFilter::Float);duration->getInputNode()->setMaxLabelScale(.6f);m_mainLayer->addChild(duration);
        rate=TextInput::create(58,"");rate->setPosition({400,73});rate->setString(number(config.rate));rate->setCommonFilter(CommonFilter::Float);rate->getInputNode()->setMaxLabelScale(.6f);m_mainLayer->addChild(rate);
        for(int i=0;i<2;++i){auto slider=Slider::create(this,menu_selector(EasingWindow::onSlider),.7f);slider->getThumb()->setTag(i+1);slider->setValue(i?std::clamp((float)((config.rate-.1)/4.9),0.f,1.f):std::clamp((float)(config.fade/5),0.f,1.f));slider->setLiveDragging(true);placeSlider(m_mainLayer,slider,{i?365.f:96.f,42},.85f);auto input=i?rate:duration;input->setPositionX(sliderRightEdge(m_mainLayer,slider)-input->getScaledContentSize().width/2);}
        auto changed=[this](auto const&){if(read())restart();};duration->setCallback(changed);rate->setCallback(changed);
        button(m_buttonMenu,"OK",226,30,64,[this]{if(!read()){FLAlertLayer::create("Check values","Enter a valid Duration and Ease Rate.","OK")->show();return;}commit(config);onClose(nullptr);});
        select(config.easing);restart();scheduleUpdate();return true;
    }
    void update(float dt)override{
        bool focused=duration->getInputNode()->m_selected;if(durationFocused&&!focused&&read())duration->setString(fmt::format("{:.2f}",config.fade));durationFocused=focused;
        elapsed+=std::clamp(dt,0.f,.1f);float durationSeconds=std::max(.01f,(float)config.fade);
        if(elapsed>durationSeconds+.5f)elapsed=0;
        for(int i=0;i<19;++i){actions[i]->update(std::clamp(elapsed/durationSeconds,0.f,1.f));markers[i]->setPosition({14+probes[i]->getPositionX()*70,14});}
    }
public:
    static EasingWindow* create(Config const& c,std::function<void(Config const&)> changed,bool snapping=true,Config defaults=factoryConfig()){auto p=new EasingWindow;p->snapping=snapping;p->defaults=defaults;if(p->setup(c,changed)){p->autorelease();return p;}delete p;return nullptr;}
};
