#pragma once
#include "IconGeometry.hpp"
#include "IconSprites.hpp"
namespace parralen {
inline void putButtonIcon(CCMenuItemSpriteExtra* button,CCNode* icon){
    auto previous=typeinfo_cast<CCNodeRGBA*>(button->getNormalImage());auto opacity=previous?previous->getOpacity():GLubyte(255);
    CCNodeRGBA* sprite;
    if(icon->getID()=="parralen-triangle-button"){
        auto measure=CircleButtonSprite::create(CCNode::create());measure->setScale(.38f);
        sprite=static_cast<CCNodeRGBA*>(icon);sprite->setScale(measure->getScaledContentSize().width*1.68f/32);
    }else{auto circle=CircleButtonSprite::create(icon);circle->setScale(.57f);sprite=circle;}
    sprite->setCascadeOpacityEnabled(true);sprite->setOpacity(opacity);
    button->setNormalImage(sprite);
    // setNormalImage uses the unscaled image size. Restore a visual-sized hit
    // box and centre the image explicitly, including after Play/Pause swaps.
    auto size=sprite->getScaledContentSize();button->setContentSize(size);button->setAnchorPoint({.5f,.5f});button->ignoreAnchorPointForPosition(false);sprite->setAnchorPoint({.5f,.5f});sprite->setPosition(size/2);
}
inline CCNode* buttonGlyph(ButtonIcon kind){
    auto canvas=CCNodeRGBA::create();canvas->setCascadeOpacityEnabled(true);canvas->setContentSize({32,32});canvas->setAnchorPoint({.5f,.5f});canvas->ignoreAnchorPointForPosition(false);
    if (kind == ButtonIcon::AddAbove || kind == ButtonIcon::AddBelow) {
        const bool above = kind == ButtonIcon::AddAbove;
        canvas->setID("parralen-triangle-button");
        auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        arrow->setRotation(above ? 90 : -90);
        arrow->setFlipY(above);
        arrow->setScale(30 / std::max(arrow->getContentSize().width, arrow->getContentSize().height));
        arrow->setPosition({16, 16});
        canvas->addChild(arrow);
        auto plus = buttonGlyph(ButtonIcon::Plus);
        plus->setScale(.45f);
        plus->setPosition({16, above ? 14.f : 18.f});
        canvas->addChild(plus);
        return canvas;
    }
    static std::map<ButtonIcon,Ref<CCTexture2D>> textures;
    if(!textures.contains(kind)){
        auto png=iconBytes(kind);if(!png.data)return canvas;
        std::vector<unsigned char> bytes(png.data,png.data+png.size);auto image=new CCImage;
        bool decoded=image->initWithImageData(bytes.data(),(int)bytes.size(),CCImage::kFmtPng);
        auto texture=new CCTexture2D;bool loaded=decoded&&texture->initWithImage(image);image->release();
        if(!loaded){texture->release();log::error("Parallen icon artwork could not be loaded");return canvas;}
        textures[kind]=texture;texture->release();
    }
    auto sprite = CCSprite::createWithTexture(textures.at(kind).data());
    sprite->setScale(41 / std::max(sprite->getContentSize().width, sprite->getContentSize().height));
    sprite->setPosition({16, 16});
    canvas->addChild(sprite);
    return canvas;
}
inline ButtonIcon glyphForTip(std::string_view tip){
    if(tip.find("Expand")!=tip.npos)return ButtonIcon::Expand;
    if(tip.find("Collapse")!=tip.npos)return ButtonIcon::Collapse;
    if(tip.find("Switch")!=tip.npos)return ButtonIcon::Switch;
    if(tip.find("Reset")!=tip.npos)return ButtonIcon::Reset;
    if(tip.find("Warp")!=tip.npos)return ButtonIcon::Warp;
    if(tip.find("Insert above")!=tip.npos)return ButtonIcon::AddAbove;
    if(tip.find("Insert below")!=tip.npos)return ButtonIcon::AddBelow;
    if(tip.find("Remove selected")!=tip.npos)return ButtonIcon::Minus;
    if(tip.find("Side-scrolling")!=tip.npos)return ButtonIcon::DoubleArrow;
    if(tip.find("Play")!=tip.npos)return ButtonIcon::Play;
    if(tip.find("settings")!=tip.npos||tip.find("Easing")!=tip.npos)return ButtonIcon::Cog;
    return ButtonIcon::None;
}
}

