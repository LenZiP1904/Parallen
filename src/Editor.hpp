#pragma once
#include "Core.hpp"
#include <Geode/Geode.hpp>
#include <Geode/binding/EnterEffectObject.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <Geode/binding/TextGameObject.hpp>

namespace parralen {
using namespace geode::prelude;
struct Rig {
    Config config;
    std::vector<double> original;
    int spawn=0;
    bool editSet=false;
    bool hasMarker=false;
    int parentIndex=0;
    std::vector<double> baseline;
    double x=0,y=0;
};
struct Inventory {
    std::set<int> used;
    std::set<int> effects;
    std::vector<Rig> rigs;
    std::vector<Rig> edits;
};
inline Inventory inventory(LevelEditorLayer* layer,CCArray* ignored=nullptr) {
    Inventory result;
    std::map<int,std::map<int,Object>> bySpawn;
    std::map<int,std::vector<Object>> editsBySpawn;
    std::map<int,std::pair<double,double>> spawnPositions;
    std::set<int> markerSpawns;std::vector<Object> metadata;
    for(auto obj: CCArrayExt<GameObject*>(layer->m_objects)) {
        if(ignored&&ignored->containsObject(obj))continue;
        // Include references, not just memberships, when finding a genuinely unused Spawn GID.
        auto data=parse(obj->getSaveString(layer));
        if(isConfigMetadata(data))metadata.push_back(data);
        if(obj->m_objectID==rigMarkerID){auto groups=data.find(57);if(groups!=data.end()){std::istringstream stream(groups->second);std::string group;while(std::getline(stream,group,'.'))if(auto id=parseInteger(group,true))markerSpawns.insert(*id);}}
        for(int key:{51,71,225,95}) {int id=integer(data,key);if(id>0&&id<=maxGroup)result.used.insert(id);}
        for(int key:{57,274}) {
            auto it=data.find(key);if(it==data.end())continue;
            std::istringstream s(it->second);std::string g;
            while(std::getline(s,g,'.')){if(auto id=parseInteger(g,true);id&&*id>=-maxGroup&&*id<=maxGroup&&*id!=0)result.used.insert(std::abs(*id));}
        }
        if(obj->m_objectID==1268)spawnPositions[integer(data,51)]={real(data,2),real(data,3)};
        if(obj->m_objectID==3013&&integer(data,355)==1){
            auto groups=data.find(57);if(groups!=data.end()){
                std::istringstream stream(groups->second);std::string group;
                while(std::getline(stream,group,'.'))if(auto id=parseInteger(group,true))editsBySpawn[*id].push_back(data);
            }
        }
        if(obj->m_objectID!=3008)continue;
        int effect=integer(data,225);if(effect)result.effects.insert(effect);
        if(effect!=integer(data,51)||!data.contains(57))continue;
        // One activation group is used by all triggers in this rig.
        std::istringstream groups(data[57]);std::string g;
        while(std::getline(groups,g,'.'))if(auto id=parseInteger(g,true))bySpawn[*id][effect]=data;
    }
    auto configurations=readConfigObjects(metadata);
    for(auto const& [spawn, entries]:bySpawn){
        if(!configurations.contains(spawn)){std::vector<Object> ordered;for(auto const& [id,o]:entries)ordered.push_back(o);for(auto const& meta:metadata)if(hasGroup(meta,spawn))if(auto recovered=recoverTruncatedConfig(meta,ordered)){configurations[spawn]=*recovered;break;}}
        if(entries.size()<3&&!configurations.contains(spawn))continue;
        Rig r;r.spawn=spawn;r.config.layers=(int)entries.size();r.config.start=entries.begin()->first;r.config.spawn=spawn;
        bool modern=configurations.contains(spawn);if(modern)r.config=configurations.at(spawn);
        if(r.config.layers!=(int)entries.size())continue;
        Layout layout(r.config);bool valid=true;int i=0;
        for(;i<r.config.layers;++i){
            int gid=layout.layer(i);if(!entries.contains(gid)){valid=false;break;}auto const& o=entries.at(gid);
            double s=real(o,233,1);
            if(gid!=layout.layer(i)||integer(o,71)!=layout.point(i)||std::abs(s-real(o,235,1))>1e-5||s<=0||!std::isfinite(s))valid=false;
            r.original.push_back(s);
        }
        if(!valid||(!modern&&(!std::is_sorted(r.original.begin(),r.original.end())||r.original.front()>1||r.original.back()<1)))continue;
        r.config.minimum=*std::min_element(r.original.begin(),r.original.end());r.config.maximum=*std::max_element(r.original.begin(),r.original.end());
        if(spawnPositions.contains(spawn)){r.x=spawnPositions[spawn].first;r.y=spawnPositions[spawn].second;}
        else{r.x=real(entries.begin()->second,2)-30;r.y=real(entries.begin()->second,3)+100;}
        result.rigs.push_back(r);
    }
    std::sort(result.rigs.begin(),result.rigs.end(),[](auto const&a,auto const&b){return a.config.start<b.config.start;});
    for(auto const& [spawn,entries]:editsBySpawn){
        if(!spawnPositions.contains(spawn))continue;
        for(int i=0;i<(int)result.rigs.size();++i){
            Config base=result.rigs[i].config;base.spawn=spawn;
            if(configurations.contains(spawn))base=configurations.at(spawn);
            if(auto recovered=recoverEditSet(base,entries)){
                Rig edit;edit.config=recovered->config;edit.original=recovered->values;edit.baseline=result.rigs[i].original;
                edit.spawn=spawn;edit.editSet=true;edit.parentIndex=i;edit.x=spawnPositions[spawn].first;edit.y=spawnPositions[spawn].second;
                edit.hasMarker=markerSpawns.contains(spawn);
                result.edits.push_back(edit);break;
            }
        }
    }
    return result;
}
// Link directly in the level; the toolbar command can be disabled by UI state.
inline void linkRigNumbers(EditorUI* ui,CCArray* created,std::vector<Object> const& expected){
    std::set<int> numbered;for(auto const& o:expected)if(isRigNumber(o,integer(o,57)))numbered.insert(integer(o,57));
    // Restore the exact native text after the import path has normalised it.
    // Metadata is already split below the native per-text save limit.
    std::set<GameObject*> written;
    for(auto const& o:expected){bool metadata=isConfigMetadata(o),numeric=isRigNumber(o,integer(o,57));if(!metadata&&!numeric)continue;
        for(auto object:CCArrayExt<GameObject*>(created)){if(written.contains(object)||object->m_objectID!=914)continue;
            auto data=parse(object->getSaveString(ui->m_editorLayer));if(!hasGroup(data,integer(o,57))||(metadata?!isConfigMetadata(data):!isRigNumber(data,integer(o,57))))continue;
            if(auto text=typeinfo_cast<TextGameObject*>(object)){auto value=unbase64(o.at(31));text->updateTextObject(value,false);text->m_text=value;written.insert(object);break;}
        }
    }
    std::vector<Object> saved;for(auto object:CCArrayExt<GameObject*>(created))saved.push_back(parse(object->getSaveString(ui->m_editorLayer)));
    auto wanted=readConfigObjects(expected),actual=readConfigObjects(saved);
    for(auto const& [spawn,c]:wanted)if(!actual.contains(spawn)||encodeConfig(c)!=encodeConfig(actual.at(spawn))){log::error("Parallen metadata validation: spawn {}, expected parts {}, written texts {}, recovered rigs {}",spawn,expected.size(),written.size(),actual.size());for(auto object:CCArrayExt<GameObject*>(created))ui->deleteObject(object,true);throw std::runtime_error("GD did not retain the complete parallax settings. Generation was cancelled.");}

    using AreaKey=std::pair<int,int>;
    std::set<AreaKey> wantedAreaLabels;
    for(auto const& object:expected)if(isAreaScaleGroupLabel(object,integer(object,57),integer(object,51)))wantedAreaLabels.emplace(integer(object,57),integer(object,51));
    std::map<int,GameObject*> cogs,numbers;
    std::map<AreaKey,GameObject*> areaTriggers,areaLabels;
    for(auto object:CCArrayExt<GameObject*>(created)){
        int type=object->m_objectID;
        if(type!=rigMarkerID&&type!=914&&type!=3008&&type!=3013)continue;
        auto data=parse(object->getSaveString(ui->m_editorLayer));int spawn=integer(data,57),gid=integer(data,51);
        if(type==rigMarkerID&&numbered.contains(spawn))cogs[spawn]=object;
        else if(type==914){
            if(numbered.contains(spawn)&&isRigNumber(data,spawn))numbers[spawn]=object;
            else if(wantedAreaLabels.contains({spawn,gid})&&isAreaScaleGroupLabel(data,spawn,gid))areaLabels[{spawn,gid}]=object;
        }else if(wantedAreaLabels.contains({spawn,gid}))areaTriggers[{spawn,gid}]=object;
    }
    auto failLink=[&](char const* message){for(auto object:CCArrayExt<GameObject*>(created))ui->deleteObject(object,true);throw std::runtime_error(message);};
    auto tryLinkPair=[&](GameObject* anchor,GameObject* text){
        if(!anchor||!text)return false;
        auto pair=CCArray::create();pair->addObject(anchor);pair->addObject(text);ui->m_editorLayer->groupStickyObjects(pair);
        auto linked=ui->m_editorLayer->getStickyGroup(anchor->m_linkedGroup);
        return anchor->m_linkedGroup>0&&text->m_linkedGroup==anchor->m_linkedGroup&&linked&&linked->containsObject(anchor)&&linked->containsObject(text)&&integer(parse(text->getSaveString(ui->m_editorLayer)),108)==anchor->m_linkedGroup;
    };
    for(int spawn:numbered){if(!tryLinkPair(cogs.contains(spawn)?cogs.at(spawn):nullptr,numbers.contains(spawn)?numbers.at(spawn):nullptr))failLink("GD could not link the cog and number. Generation was cancelled.");}
    // Area Scale labels are a convenience. Some GD trigger types refuse native
    // sticky links, so keep the generated rig even when that link is rejected.
    for(auto const& key:wantedAreaLabels)if(!tryLinkPair(areaTriggers.contains(key)?areaTriggers.at(key):nullptr,areaLabels.contains(key)?areaLabels.at(key):nullptr))log::warn("Could not link Area Scale Group ID label for spawn {} / group {}; keeping generated objects",key.first,key.second);
    ui->deselectAll();
}
inline void replaceParallax(EditorUI* ui,CCArray* previous,std::vector<Object> const& objects){
    std::string text;for(auto const&o:objects)text+=serialize(o);
    auto created=ui->m_editorLayer->createObjectsFromString(text,true,true);
    if(!created||created->count()!=objects.size()){
        if(created)for(auto object:CCArrayExt<GameObject*>(created))ui->deleteObject(object,true);
        throw std::runtime_error("Replacement could not be created. The existing parallax was retained.");
    }
    linkRigNumbers(ui,created,objects);
    auto restore=UndoObject::createWithArray(previous,UndoCommand::DeleteMulti);
    auto removeNew=UndoObject::createWithArray(created,UndoCommand::Paste);
    ui->deselectAll();
    for(auto object:CCArrayExt<GameObject*>(previous))ui->deleteObject(object,true);
    // Native undo stores deletion and insertion separately: undo twice restores
    // the previous set, and redo twice reapplies the replacement.
    ui->m_editorLayer->m_undoObjects->addObject(restore);ui->m_editorLayer->m_undoObjects->addObject(removeNew);
    ui->selectObjects(created,true);ui->updateButtons();
}
inline void insert(EditorUI* ui,std::vector<Object> const& objects) {
    std::string text;for(auto const&o:objects)text+=serialize(o);
    auto created=ui->m_editorLayer->createObjectsFromString(text,true,true);
    if(!created||created->count()!=objects.size())throw std::runtime_error("GD did not create the complete rig. Undo the insertion if any objects appeared.");
    linkRigNumbers(ui,created,objects);
    if(created&&created->count())ui->m_editorLayer->m_undoObjects->addObject(UndoObject::createWithArray(created,UndoCommand::Paste));
    ui->deselectAll();ui->selectObjects(created,true);ui->updateButtons();
}
// Use the game's own membership/target remapper on a staged copy. Keep the
// live objects until every replacement has been created successfully.
inline void regroupLevel(EditorUI* ui,std::map<int,int> const& mapping,std::vector<Object> const& additional={},CCArray* removed=nullptr,std::set<int> const& manuallyChanged={}){
    auto layer=ui->m_editorLayer;auto inv=inventory(layer);
    auto remaining=removed?inventory(layer,removed):inv;
    std::set<int> targets;for(auto [from,to]:mapping){if(from<1||from>maxGroup||to<1||to>maxGroup||!targets.insert(to).second)throw std::runtime_error("The group remap is not one-to-one.");if(remaining.used.contains(to)&&!mapping.contains(to))throw std::runtime_error("A destination Group ID is now occupied. Reopen the regroup confirmation.");}
    Ref<CCArray> originals=CCArray::create();std::string text;
    for(auto object:CCArrayExt<GameObject*>(layer->m_objects)){originals->addObject(object);text+=object->getSaveString(layer)+";";}
    Ref<CCArray> staged=layer->createObjectsFromString(text,true,true);
    if(!staged||staged->count()!=originals->count()){
        if(staged)for(auto object:CCArrayExt<GameObject*>(staged))ui->deleteObject(object,true);
        throw std::runtime_error("Could not stage the complete level. Existing objects were retained.");
    }
    std::vector<Object> result;
    auto mapped=[&](int id){auto it=mapping.find(id);return it==mapping.end()?id:it->second;};
    std::map<int,int> temporary;bool chained=false;for(auto [from,to]:mapping)if(mapping.contains(to))chained=true;
    try{if(chained){auto occupied=inv.used;for(auto [from,to]:mapping){occupied.insert(from);occupied.insert(to);}for(auto [from,to]:mapping){int free=unusedSpawn(occupied);occupied.insert(free);temporary[from]=free;}}}catch(...){for(auto object:CCArrayExt<GameObject*>(staged))ui->deleteObject(object,true);throw;}
    auto mapConfig=[&](Config c){initializeRows(c);for(int i=0;i<c.layers;++i)if(manuallyChanged.contains(c.ids[i]))c.manualIDs[i]=true;return remapConfigGroups(c,mapping);};
    try{
        int index=0;for(auto object:CCArrayExt<GameObject*>(staged)){
            bool skip=removed&&removed->containsObject(originals->objectAtIndex(index++));if(skip)continue;
            auto before=parse(object->getSaveString(layer));
            if(temporary.empty()){for(auto [from,to]:mapping)ui->replaceGroupID(object,from,to);}
            else{for(auto [from,temp]:temporary)ui->replaceGroupID(object,from,temp);for(auto [from,temp]:temporary)ui->replaceGroupID(object,temp,mapping.at(from));}
            auto after=parse(object->getSaveString(layer));
            // Parent groups are a separate native list. Preserve '+'/'-' flags.
            if(before.contains(274)){std::istringstream stream(before.at(274));std::string item,value;while(std::getline(stream,item,'.')){try{int id=std::stoi(item);if(!value.empty())value+='.';value+=(item.starts_with("+")?"+":id<0?"-":"")+std::to_string(mapped(std::abs(id)));}catch(...){throw std::runtime_error("An unsupported parent-group reference was found.");}}after[274]=value;}
            // Area effect IDs share the layer linkage, unlike item/color IDs.
            if(object->m_objectID==3008||object->m_objectID==3006||object->m_objectID==3013)if(before.contains(225))after[225]=std::to_string(mapped(integer(before,225)));
            if(isConfigMetadata(before))continue;
            result.push_back(std::move(after));
        }
        // Older rigs did not carry metadata. Add it so an otherwise valid rig
        // stays reopenable after its IDs are no longer consecutive.
        auto wasRemoved=[&](Rig const& r){if(!removed)return false;for(auto object:CCArrayExt<GameObject*>(removed))if(object->m_objectID==1268&&integer(parse(object->getSaveString(layer)),51)==r.spawn)return true;return false;};
        for(auto const& rig:inv.rigs)if(!wasRemoved(rig)){auto c=mapConfig(rig.config);c.overrides=rig.original;auto metadata=configObjects(c,rig.x,rig.y);result.insert(result.end(),metadata.begin(),metadata.end());}
        for(auto const& rig:inv.edits)if(!wasRemoved(rig)){auto c=mapConfig(rig.config);c.overrides=rig.original;auto metadata=configObjects(c,rig.x,rig.y);result.insert(result.end(),metadata.begin(),metadata.end());}
        result.insert(result.end(),additional.begin(),additional.end());
    }catch(...){for(auto object:CCArrayExt<GameObject*>(staged))ui->deleteObject(object,true);throw;}
    for(auto object:CCArrayExt<GameObject*>(staged))ui->deleteObject(object,true);
    replaceParallax(ui,originals,result);
    ui->deselectAll();ui->updateButtons();
}
}
