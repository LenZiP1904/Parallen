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
    if (auto* value = static_cast<CCString*>(ui->getUserObject(stateKey)))
        return std::string_view(value->getCString()) == "font";
    auto* mod = storage();
    return !mod || mod->getSavedValue<std::string>(saveKey, "font") != "parallen";
}
inline constexpr char fontToolbarRef[] = "lenzip.editor-tools/font-toolbar-ref";
inline constexpr char fontBackgroundRef[] = "lenzip.editor-tools/font-background-ref";

// Retain the original green ButtonSprite geometry. Changing the image at
// runtime can resize the node and invalidate the native custom-tab grid.
inline void setSelectorAppearance(ButtonSprite* sprite, bool chosen) {
    if (sprite && sprite->m_bgSprite)
        sprite->m_bgSprite->setColor(chosen ? ccColor3B{255,255,255} : ccColor3B{160,160,160});
}
inline void registerSelector(EditorUI* ui, char const* id, ButtonSprite* sprite) {
    ui->setUserObject(id, sprite);
    setSelectorAppearance(sprite, std::string_view(id) == fontSelector ? fontSelected(ui) : !fontSelected(ui));
}
inline void syncSelector(EditorUI* ui, char const* id, bool chosen) {
    // Use the actual visible item when available, including the CCMenuItemExt
    // subclass. Both mods construct its normal image as ButtonSprite.
    if (auto* node = ui->getChildByIDRecursive(id)) {
        auto* item = static_cast<CCMenuItemSpriteExtra*>(node);
        setSelectorAppearance(static_cast<ButtonSprite*>(item->getNormalImage()), chosen);
    }
    setSelectorAppearance(static_cast<ButtonSprite*>(ui->getUserObject(id)), chosen);
}
inline bool hasSelectedObjects(EditorUI* ui) {
    return ui->m_selectedObject || (ui->m_selectedObjects && ui->m_selectedObjects->count() > 0);
}
inline void syncFontAction(EditorUI* ui, bool font) {
    auto* button = static_cast<CCMenuItemSpriteExtra*>(ui->getUserObject(fontToolbarRef));
    if (!button) return;
    bool enabled = font && hasSelectedObjects(ui);
    button->setVisible(font);
    if (button->isEnabled() != enabled) button->setEnabled(enabled);
    // Match the native movement tools: green when enabled, dim green when
    // unavailable. Never replace or resize the button's image.
    if (auto* bg = static_cast<NineSlice*>(button->getUserObject(fontBackgroundRef)))
        bg->setColor(enabled ? ccColor3B{255,255,255} : ccColor3B{160,160,160});
}
inline void sync(EditorUI* ui) {
    bool font = fontSelected(ui);
    syncFontAction(ui, font);
    if (auto* n = ui->getChildByIDRecursive(parallenToolbar)) n->setVisible(!font);
    syncSelector(ui, fontSelector, font);
    syncSelector(ui, parallenSelector, !font);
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
inline ButtonSprite* squareSprite(CCMenuItemSpriteExtra* reference, char const* caption) {
    if (!reference || !reference->getNormalImage()) return nullptr;
    auto* image = reference->getNormalImage();
    auto size = image->getContentSize();
    if (size.width <= 0 || size.height <= 0) return nullptr;
    auto* sprite = ButtonSprite::create(caption, int(std::round(size.width)),0,.8f,true,"goldFont.fnt","GJ_button_01.png",size.height);
    if (!sprite) return nullptr;
    sprite->setContentSize(size);
    if (sprite->m_bgSprite) {
        sprite->m_bgSprite->setContentSize(size);
        sprite->m_bgSprite->setPosition(size/2.f);
    }
    if (sprite->m_label) {
        auto height = sprite->m_label->getContentHeight();
        if (height > 0) sprite->m_label->setScale(size.height * .6f / height);
        sprite->m_label->setPosition(size/2.f);
    }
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
