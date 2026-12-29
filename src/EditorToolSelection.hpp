#pragma once
#include <Geode/Geode.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/EditButtonBar.hpp>
#include <Geode/ui/NineSlice.hpp>

namespace lenziptools {
using namespace geode::prelude;
inline constexpr char fontSelector[] = "lenzip.custom-font/font-button";
inline constexpr char parallenSelector[] = "bryce.parralen/tool-selector";
inline constexpr char fontToolbar[] = "lenzip.custom-font/toolbar-button";
inline constexpr char parallenToolbar[] = "parralen-button";
inline constexpr char stateKey[] = "lenzip.editor-tools/active-tool";
inline constexpr char saveKey[] = "shared-editor-tool";

inline Mod* storage() {
    auto* loader = Loader::get();
    if (auto* mod = loader->getLoadedMod("lenzip.custom-font")) return mod;
    return loader->getLoadedMod("bryce.parralen");
}
inline bool fontAvailable() { return Loader::get()->isModLoaded("lenzip.custom-font"); }
inline bool parallenAvailable() { return Loader::get()->isModLoaded("bryce.parralen"); }
inline bool fontSelected(EditorUI* ui) {
    if (!fontAvailable()) return false;
    if (!parallenAvailable()) return true;
    if (auto* value = typeinfo_cast<CCString*>(ui->getUserObject(stateKey)))
        if (auto* text = value->getCString()) return std::string_view(text) == "font";
    auto* mod = storage();
    return !mod || mod->getSavedValue<std::string>(saveKey, "font") != "parallen";
}

inline constexpr char fontLabelTopId[] = "lenzip.editor-tools/font-label-top";
inline constexpr char fontLabelBottomId[] = "lenzip.editor-tools/font-label-bottom";
inline constexpr char fontBackgroundId[] = "lenzip.editor-tools/font-background";

inline bool hasSelectedObjects(EditorUI* ui) {
    // Native selection arrays are not safe to inspect before entry or
    // after the editor's scene has exited.
    if (!ui || !ui->isRunning()) return false;
    return ui->m_selectedObject || (ui->m_selectedObjects && ui->m_selectedObjects->count() > 0);
}
inline void syncFontAction(EditorUI* ui, bool font) {
    if (!ui) return;
    auto* button = typeinfo_cast<CCMenuItemSpriteExtra*>(ui->getChildByIDRecursive(fontToolbar));
    if (!button) return;
    bool selected=hasSelectedObjects(ui);
    auto* image=button->getNormalImage();
    auto* top=image?typeinfo_cast<CCLabelBMFont*>(image->getChildByID(fontLabelTopId)):nullptr;
    auto* bottom=image?typeinfo_cast<CCLabelBMFont*>(image->getChildByID(fontLabelBottomId)):nullptr;
    bool enabled = font && (selected || (top&&bottom));
    if(top&&bottom){
        auto color=selected?ccColor3B{255,255,255}:ccColor3B{100,190,255};
        top->setColor(color);bottom->setColor(color);
    }
    button->setVisible(font);
    if (button->isEnabled() != enabled) button->setEnabled(enabled);
    if (auto* image = button->getNormalImage())
        if (auto* bg = typeinfo_cast<NineSlice*>(image->getChildByID(fontBackgroundId)))
            bg->setColor(enabled ? ccColor3B{255,255,255} : ccColor3B{160,160,160});
}
inline void sync(EditorUI* ui) {
    if (!ui) return;
    bool font = fontSelected(ui);
    syncFontAction(ui, font);
    if (auto* n = ui->getChildByIDRecursive(parallenToolbar)) n->setVisible(!font);


}
inline void select(EditorUI* ui, bool font) {
    if ((font && !fontAvailable()) || (!font && !parallenAvailable())) return;
    auto* value = font ? "font" : "parallen";
    ui->setUserObject(stateKey, CCString::create(value));
    if (auto* mod = storage()) mod->setSavedValue(saveKey, std::string(value));
    sync(ui);
}
inline CCNode* findFrame(CCNode* root, CCSpriteFrame* frame) {
    if (!root || !frame) return nullptr;
    if (auto* sprite = typeinfo_cast<CCSprite*>(root); sprite && sprite->isFrameDisplayed(frame)) return sprite;
    if (auto* kids = root->getChildren())
        for (auto* child : CCArrayExt<CCNode*>(kids))
            if (auto* found = findFrame(child, frame)) return found;
    return nullptr;
}
inline CCMenuItemSpriteExtra* warpButton(EditorUI* ui) {
    auto* frame = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName("edit_warpBtn_001.png");
    auto* node = findFrame(ui, frame);
    while (node && !typeinfo_cast<CCMenuItemSpriteExtra*>(node)) node = node->getParent();
    return typeinfo_cast<CCMenuItemSpriteExtra*>(node);
}
inline CCPoint toolbarSlot(CCMenuItemSpriteExtra* warp) {
    float step = warp->getScaledContentSize().width + 3.f;
    if (auto* parent = warp->getParent())
        for (auto* n : CCArrayExt<CCNode*>(parent->getChildren())) {
            if (n == warp || n->getID() == fontToolbar || n->getID() == parallenToolbar) continue;
            if (std::abs(n->getPositionY() - warp->getPositionY()) < 1) {
                float distance = warp->getPositionX() - n->getPositionX();
                if (distance > 0 && distance < step + 15) step = distance;
            }
        }
    return warp->getPosition() + CCPoint{step, 0};
}
inline ButtonSprite* squareSprite(CCMenuItemSpriteExtra* reference, char const* upper, char const* lower) {
    if (!reference || !reference->getNormalImage()) return nullptr;
    auto* image = reference->getNormalImage();
    auto size = image->getContentSize();
    if (size.width <= 0 || size.height <= 0) return nullptr;
    auto* sprite = ButtonSprite::create("", int(std::round(size.width)),0,.8f,true,"goldFont.fnt","GJ_button_01.png",size.height);
    if (!sprite) return nullptr;
    sprite->setContentSize(size);
    if (sprite->m_bgSprite) {
        sprite->m_bgSprite->setColor({255,255,255});
        sprite->m_bgSprite->setContentSize(size);
        sprite->m_bgSprite->setPosition(size/2.f);
    }
    if(sprite->m_label)sprite->m_label->setVisible(false);
    auto* top=CCLabelBMFont::create(upper,"bigFont.fnt");
    auto* bottom=CCLabelBMFont::create(lower,"bigFont.fnt");
    if(!top||!bottom)return nullptr;
    float maxW=0,maxH=0;
    for(auto word:{"CUST","FONT","PARA","LLEN"}){
        auto* sample=CCLabelBMFont::create(word,"bigFont.fnt");
        if(sample){maxW=std::max(maxW,sample->getContentWidth());maxH=std::max(maxH,sample->getContentHeight());}
    }
    if(maxW<=0||maxH<=0)return nullptr;
    float scale=std::min(size.width*.72f/maxW,size.height*.26f/maxH);
    top->setScale(scale);bottom->setScale(scale);
    top->setPosition({size.width*.5f,size.height*.64f});
    bottom->setPosition({size.width*.5f,size.height*.36f});
    sprite->addChild(top,2);sprite->addChild(bottom,2);
    sprite->setScaleX(image->getScaleX());
    sprite->setScaleY(image->getScaleY());
    return sprite;
}
inline void matchButton(CCMenuItemSpriteExtra* item, CCMenuItemSpriteExtra* ref) {
    item->setScale(ref->getScale());
    item->m_baseScale = ref->getScale();
    item->m_scaleMultiplier = ref->m_scaleMultiplier;
    item->m_animationEnabled = ref->m_animationEnabled;
}
inline unsigned int insertAfterMinus(EditorUI* ui, CCArray* items, bool afterFont) {
    if (!items || !ui->m_customTabControls || ui->m_customTabControls->count() < 4) return UINT_MAX;
    auto* minus = ui->m_customTabControls->objectAtIndex(3);
    auto index = items->indexOfObject(minus);
    if (index >= items->count()) return UINT_MAX;
    if (afterFont && index+1 < items->count()) {
        auto* node = typeinfo_cast<CCNode*>(items->objectAtIndex(index+1));
        if (node && node->getID() == fontSelector) ++index;
    }
    return index+1;
}
inline bool hasSelector(CCArray* items, std::string_view id) {
    for (auto* o : CCArrayExt<CCObject*>(items))
        if (auto* n = typeinfo_cast<CCNode*>(o); n && n->getID()==id) return true;
    return false;
}
}


