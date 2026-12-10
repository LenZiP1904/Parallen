#pragma once
#include <Geode/cocos/platform/CCImage.h>
#include <Geode/cocos/textures/CCTexture2D.h>

namespace parralen {
inline void axisFontFillOnly(CCLabelBMFont* label){
    // Retain the exact native glyphs and layout. Only this private texture copy
    // loses the baked dark outline/shadow; all rendering uses GD's normal shader.
    static std::map<std::string,Ref<CCTexture2D>> cache;
    auto original=label->getTexture();
    auto atlas=std::string(label->getConfiguration()->getAtlasName());
    auto key=atlas+fmt::format("/{}x{}",original->getPixelsWide(),original->getPixelsHigh());
    if(!cache.contains(key)){
        auto stem=atlas;
        if(stem.ends_with("-uhd.png"))stem.resize(stem.size()-8);
        else if(stem.ends_with("-hd.png"))stem.resize(stem.size()-7);
        else if(stem.ends_with(".png"))stem.resize(stem.size()-4);
        Ref<CCImage> image;
        for(auto const& path:std::vector<std::string>{atlas,stem+".png",stem+"-hd.png",stem+"-uhd.png"}){
            auto candidate=new CCImage;
            bool loaded=candidate->initWithImageFile(path.c_str());
            if(loaded&&candidate->getWidth()==original->getPixelsWide()&&candidate->getHeight()==original->getPixelsHigh()&&candidate->getBitsPerComponent()==8){image=candidate;candidate->release();break;}
            candidate->release();
        }
        if(!image){log::error("Parallen: cannot read matching native axis font atlas {}",atlas);return;}
        size_t count=size_t(image->getWidth())*image->getHeight();
        auto source=image->getData();int channels=image->hasAlpha()?4:3;
        std::vector<unsigned char> pixels(count*4);
        for(size_t i=0;i<count;++i){
            auto input=source+i*channels;
            float alpha=channels==4?input[3]/255.f:1.f;
            float brightness=std::min({input[0],input[1],input[2]})/255.f;
            if(image->isPremultipliedAlpha()&&alpha>0)brightness/=alpha;
            float t=std::clamp((brightness-.5f)/.35f,0.f,1.f);
            float coverage=t*t*(3-2*t);
            pixels[i*4]=pixels[i*4+1]=pixels[i*4+2]=255;
            pixels[i*4+3]=(unsigned char)std::round(alpha*coverage*255);
        }
        auto texture=new CCTexture2D;
        if(!texture->initWithData(pixels.data(),kCCTexture2DPixelFormat_RGBA8888,original->getPixelsWide(),original->getPixelsHigh(),original->getContentSizeInPixels())){
            texture->release();log::error("Parallen: axis font texture creation failed");return;
        }
        cache[key]=texture;texture->release();
        log::info("Parallen: created shader-free fill-only axis font {}",key);
    }
    auto texture=cache.at(key).data();
    label->setTexture(texture);
    for(auto child:CCArrayExt<CCNode*>(label->getChildren()))if(auto glyph=typeinfo_cast<CCSprite*>(child)){glyph->setTexture(texture);glyph->setOpacityModifyRGB(false);}
    label->setOpacityModifyRGB(false);
    label->setBlendFunc({GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA});
}
}
