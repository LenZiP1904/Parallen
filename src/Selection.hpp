#pragma once
#include "Window.hpp"

namespace parralen {
inline bool selectedParallaxMarker(EditorUI* ui){
    auto selected = ui->getSelectedObjects();
    if (!selected) return false;
    for (auto object : CCArrayExt<GameObject*>(selected)) {
        const auto id = object->m_objectID;
        if (id != rigMarkerID && id != 914) continue;
        // Only the linked, native-size text can be the cog's rig number.
        // This avoids serializing every selected text label in large selections.
        if(id==914&&(object->m_linkedGroup<=0||std::abs(object->getScaleX()-.4f)>.01f))continue;

        const auto data = parse(object->getSaveString(ui->m_editorLayer));
        if (data.contains(57) && (id == rigMarkerID || isRigNumberText(data))) return true;
    }
    return false;
}

// Marker setup is accessible through native cog/Edit Special, not the toolbar.
inline bool openSelectedParallax(EditorUI* ui){
    if(!selectedParallaxMarker(ui))return false;
    auto inv=inventory(ui->m_editorLayer);
    std::set<int> edits,bases;GameObject* editMarker=nullptr;
    bool cogSelected = false;
    if(auto selected=ui->getSelectedObjects())for(auto object:CCArrayExt<GameObject*>(selected)){
        if(object->m_objectID!=rigMarkerID&&object->m_objectID!=914)continue;
        auto data=parse(object->getSaveString(ui->m_editorLayer));
        cogSelected |= object->m_objectID == rigMarkerID && data.contains(57);
        for(int i=0;i<(int)inv.edits.size();++i){auto const& edit=inv.edits[i];
            bool linked=isRigMarker(data,edit.spawn)||isRigNumber(data,edit.spawn);
            bool legacy=!edit.hasMarker&&isRigMarker(data,inv.rigs[edit.parentIndex].spawn)&&std::abs(real(data,2)-edit.x-30)<.1&&std::abs(real(data,3)-edit.y)<.1;
            if(linked||legacy){edits.insert(i);editMarker=object;}
        }
        for(int i=0;i<(int)inv.rigs.size();++i)if(isRigMarker(data,inv.rigs[i].spawn)||isRigNumber(data,inv.rigs[i].spawn))bases.insert(i);
    }
    if(edits.size()>1){FLAlertLayer::create("Select one parallax","Select a marker for just one Edit Area Scale set.","OK")->show();return true;}
    if(edits.size()==1){auto const& edit=inv.edits[*edits.begin()];if(auto p=SetupWindow::create(ui,edit,edit.parentIndex,editMarker,true,&inv))p->show();return true;}
    if(bases.size()>1){FLAlertLayer::create("Select one parallax","Select a marker for just one rig.","OK")->show();return true;}
    if(bases.size()==1){int index=*bases.begin();if(auto p=SetupWindow::create(ui,inv.rigs[index],index,nullptr,true,&inv))p->show();return true;}
    if (!cogSelected) return false;
    FLAlertLayer::create("Parallax unavailable","The selected cog has no complete parallax data. Reopen the level or regenerate this set.","OK")->show();return true;
}
}
