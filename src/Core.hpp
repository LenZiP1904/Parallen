#pragma once
#include <algorithm>
#include <charconv>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <map>
#include <limits>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace parralen {
constexpr int maxGroup = 9999;
inline constexpr double minimumZShift=-600,maximumZShift=300;
using Object = std::map<int, std::string>;
inline std::string number(double x) {
    std::ostringstream s; s << std::fixed << std::setprecision(6) << x;
    auto v = s.str(); while (v.size() > 1 && v.back() == '0') v.pop_back();
    if (v.back() == '.') v.pop_back(); return v;
}
inline std::string serialize(Object const& o) {
    std::string s; for (auto const& [k,v] : o) s += std::to_string(k) + "," + v + ",";
    if (!s.empty()) s.back() = ';'; return s;
}
inline std::optional<int> parseInteger(std::string_view text, bool complete = false) noexcept {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    if (!text.empty() && text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() == '-' || text.front() == '+') return std::nullopt;
    }
    int value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || (complete && result.ptr != text.data() + text.size())) return std::nullopt;
    return value;
}
inline Object parse(std::string const& s) {
    Object o;
    std::istringstream stream(s.substr(0, s.find(';')));
    std::string k, v;
    while (std::getline(stream, k, ',') && std::getline(stream, v, ',')) {
        if (auto key = parseInteger(k, true)) o[*key] = v;
    }
    return o;
}
inline int integer(Object const& o, int key, int fallback = 0) {
    auto it = o.find(key);
    if (it == o.end()) return fallback;
    return parseInteger(it->second).value_or(fallback);
}
// Keep direct references, memberships and signed parent groups occupied.
inline void collectReferencedGroups(Object const& data,std::set<int>& used){
    for(int key:{51,71,225,95}) {int id=integer(data,key);if(id>0&&id<=maxGroup)used.insert(id);}
    for(int key:{57,274}){
        auto it=data.find(key);if(it==data.end())continue;
        std::istringstream stream(it->second);std::string group;
        while(std::getline(stream,group,'.'))if(auto id=parseInteger(group,true);id&&*id>=-maxGroup&&*id<=maxGroup&&*id!=0)used.insert(std::abs(*id));
    }
}
inline double real(Object const& o, int key, double fallback = 0) {
    auto it = o.find(key);
    if (it == o.end()) return fallback;
    char* end = nullptr;
    errno = 0;
    const double value = std::strtod(it->second.c_str(), &end);
    if (end == it->second.c_str() || errno == ERANGE || !std::isfinite(value)) return fallback;
    return value;
}
struct Config {
    int layers=50, start=1, spawn=9999;
    double minimum=.5, maximum=25, cx=.5, cy=.5, fade=.5, rate=2;
    bool snap=true;
    int easing=0;
    bool perspective=false;
    int above=5,below=5,helperStart=0;
    double distance=30,focal=1./3,bend=.5,zShift=0,focalReference=30;
    double focalNear=-1,focalFloor=-1,focalStep=1,focalStrength=1;
    std::string previewState;bool flipZ=false;
    std::vector<int> ids;
    std::vector<double> positions,overrides;
    std::vector<bool> manualIDs,inserted,manualScales;
};
struct Layout {
    int layers, start, points, firstPoint, bl, move, camera;
    explicit Layout(Config const& c): layers(c.layers),start(c.start),points((layers+8)/9),
        firstPoint(c.helperStart?c.helperStart:start+layers),bl(firstPoint+points),move(bl+1),camera(bl+2),ids(c.ids) {}
    std::vector<int> ids;
    int layer(int i) const {return ids.empty()?start+i:ids.at(i);}
    int point(int i) const {return firstPoint+i/9;}
};
inline void validate(Config const& c) {
    if(c.layers<(c.perspective?1:3) || c.layers>8996) throw std::runtime_error("Choose a valid layer count within the available group range.");
    if(c.start<1||c.start>maxGroup||c.helperStart<0||c.helperStart>maxGroup||Layout(c).camera>maxGroup) throw std::runtime_error("The layer and helper groups must fit within 1-9999.");
    if(c.spawn<1 || c.spawn>maxGroup) throw std::runtime_error("Spawn GID must be within 1-9999.");
    if((!c.ids.empty()&&c.ids.size()!=size_t(c.layers))||(!c.positions.empty()&&c.positions.size()!=size_t(c.layers)))throw std::runtime_error("Layer data is incomplete.");
    for(int i=0;i<(int)c.positions.size();++i)if(!std::isfinite(c.positions[i])||(i>0&&c.positions[i]<=c.positions[i-1]))throw std::runtime_error("Layer depths must be finite and ordered.");
    for(auto value:c.overrides)if(!std::isfinite(value)||value<0||value>1000000)throw std::runtime_error("Check the per-layer scale values.");
    Layout layout(c);std::set<int> assigned;
    for(int i=0;i<c.layers;++i){int id=layout.layer(i);if(id<1||id>maxGroup||!assigned.insert(id).second)throw std::runtime_error("Layer Group IDs must be unique whole numbers from 1-9999.");}
    for(int id=layout.firstPoint;id<=layout.camera;++id)if(!assigned.insert(id).second)throw std::runtime_error("A layer Group ID overlaps a helper group.");
    if(assigned.contains(c.spawn)) throw std::runtime_error("Spawn GID overlaps the layer/helper groups.");
    if(!std::isfinite(c.zShift)||c.zShift<minimumZShift||c.zShift>maximumZShift||!std::isfinite(c.focalReference)||c.focalReference<=0)throw std::runtime_error("Z Shift must be between -600 and 300.");
    if(c.perspective&&(!std::isfinite(c.distance)||c.distance<=0||c.above<0||c.below<0||c.above>8996||c.below>8996||!std::isfinite(c.focal)||!std::isfinite(c.focalStrength)||c.focalStrength<.5||c.focalStrength>2||!std::isfinite(c.bend)||c.focal<0||c.focal>1||c.bend<0||c.bend>1))throw std::runtime_error("Check the perspective controls and positive Z Spacing.");
    if(!c.perspective&&(!std::isfinite(c.minimum)||!std::isfinite(c.maximum)||c.minimum<=0||c.minimum>1||c.maximum<1||c.maximum>1000000))
        throw std::runtime_error("Min Scale must be above 0 and at most 1. Max Scale must be 1 to 1000000.");
    if(!std::isfinite(c.fade)||c.fade<0||c.fade>9999) throw std::runtime_error("Fade Time must be between 0 and 9999 seconds.");
    if(c.easing<0||c.easing>18||!std::isfinite(c.rate)||c.rate<=0||c.rate>100)throw std::runtime_error("Choose a valid easing and a rate above 0, up to 100.");
    if(!std::isfinite(c.cx)||!std::isfinite(c.cy)||c.cx<0||c.cx>1||c.cy<0||c.cy>1)
        throw std::runtime_error("Curve handle is outside the graph.");
}
inline double curve(double x, Config const& c) {
    double lo=0,hi=1;
    for(int j=0;j<48;++j){double t=(lo+hi)/2; double bx=2*(1-t)*t*c.cx+t*t; if(bx<x)lo=t;else hi=t;}
    double t=(lo+hi)/2; return 2*(1-t)*t*c.cy+t*t;
}
inline double legacyFocalDistance(Config const& c){
        double nearest=c.focalNear>=0?c.focalNear:c.positions.empty()?c.above:std::max(0.,*std::max_element(c.positions.begin(),c.positions.end()));
        double nearDepth=c.focalReference*nearest;
        // The closest endpoint reaches 50 at the strongest setting. The
        // default remains the natural 30-unit focal gap for ordinary rigs.
        double interval=c.focalNear>=0?c.focalStep:1;
        if(c.focalNear<0&&!c.positions.empty()){double previous=nearest;for(int i=int(c.positions.size())-2;i>=0;--i)if((i>=int(c.inserted.size())||!c.inserted[i])&&c.positions[i]<nearest){previous=c.positions[i];break;}interval=std::max(.0001,nearest-previous);}
        // Limit the closest original neighbour ratio to 3, proportional to depth spacing.
        double minGap=std::max({.3,nearDepth/49,c.focalReference*interval/2}),naturalGap=std::max(30.,minGap*1.05),farGap=std::max(300000.,naturalGap*10000);
        double gap=c.focal<=1./3?std::exp(std::lerp(std::log(minGap),std::log(naturalGap),c.focal*3)):
            std::exp(std::lerp(std::log(naturalGap),std::log(farGap),(c.focal-1./3)*1.5));
        return nearDepth+gap;
}
inline constexpr double minimumFocal=.45,defaultFocal=.45;
inline double focalFromSlider(double slider){return std::lerp(1.,minimumFocal,std::clamp(slider,0.,1.));}
inline double focalSliderValue(double focal){return std::clamp((1-focal)/(1-minimumFocal),0.,1.);}
inline int layerCountFromSlider(double slider){return 1+int(std::round(std::clamp(slider,0.,1.)*23));}
inline double layerCountSliderValue(int count){return std::clamp((count-1)/23.,0.,1.);}
inline double zSpacingValue(double slider){return std::round((1+std::clamp(slider,0.,1.)*29)*10)/10;}
inline double safeFocalMinimum(Config const& c){
    if(!c.perspective)return minimumFocal;
    if(c.focalFloor>=minimumFocal)return c.focalFloor;
    // Calibrate the focal slider on unshifted depths. Z Shift translates layers
    // through the camera plane without changing the slider or focal distance.
    std::vector<double> original;
    for(int i=0;i<c.layers;++i)if(i>=int(c.inserted.size())||!c.inserted[i]){double position=i<int(c.positions.size())?c.positions[i]:double(i-c.below);original.push_back(position*c.distance);}
    if(original.empty())return minimumFocal;
    std::sort(original.begin(),original.end());double nearestDepth=original.back(),span=nearestDepth-original.front();
    double lastStep=original.size()>1?nearestDepth-original[original.size()-2]:c.distance;
    // Allow strong curvature while keeping the final segment short of a cliff.
    // This prevents a terminal spike rather than merely capping its scale.
    constexpr double maximumSlope=12;
    double gap=std::max({lastStep,(span-maximumSlope*lastStep)/(maximumSlope-1),std::max(0.,nearestDepth)/59});
    double required=nearestDepth+std::max(.000001,gap);
    Config sample=c;sample.focal=minimumFocal;if(legacyFocalDistance(sample)>=required)return minimumFocal;
    double lo=minimumFocal,hi=1;for(int step=0;step<48;++step){sample.focal=(lo+hi)/2;if(legacyFocalDistance(sample)<required)lo=sample.focal;else hi=sample.focal;}
    return hi;
}
inline double focalFromSlider(double slider,Config const& c){return std::lerp(1.,safeFocalMinimum(c),std::clamp(slider,0.,1.));}
inline double focalSliderValue(double focal,Config const& c){double floor=safeFocalMinimum(c);return floor>=1?0:std::clamp((1-focal)/(1-floor),0.,1.);}
// Strength multiplies inverse focal distance: 0.5 halves perspective,
// 1 preserves the natural/saved baseline, and 2 doubles perspective.
inline double perspectiveFocalDistance(Config const& c){return legacyFocalDistance(c)/c.focalStrength;}
inline double focalStrengthFromSlider(double slider){return std::exp2(2*std::clamp(slider,0.,1.)-1);}
inline double focalStrengthSliderValue(double strength){return (std::log2(std::clamp(strength,.5,2.))+1)/2;}
inline double uncappedPointScale(Config const& c,int index){double position=index<int(c.positions.size())?c.positions[index]:double(index-c.below);double focal=perspectiveFocalDistance(c),gap=focal-(position*c.distance+c.zShift);return gap==0?std::numeric_limits<double>::infinity():focal/gap;}
inline double projectedScale(double focal,double z){
    if(z>=focal)return 60.;
    return std::min(60.,focal/std::max(focal-z,focal/60));
}

inline double snappedValue(double value,double step,double low,double high,double defaultValue){value=std::clamp(value,low,high);double result=std::clamp(std::round(value/step)*step,low,high);for(double anchor:{low,high,0.,defaultValue})if(anchor>=low&&anchor<=high&&std::abs(value-anchor)<=std::abs(value-result)+1e-10)result=anchor;return result;}
inline double zShiftValue(double slider){double offset=std::clamp(slider,0.,1.)*2-1;return std::round(offset*(offset<=0?-minimumZShift:maximumZShift)*10)/10;}
inline double zShiftSliderValue(double shift){shift=std::clamp(shift,minimumZShift,maximumZShift);return .5+shift/(shift<=0?-minimumZShift*2:maximumZShift*2);}
inline double layerDepth(Config const& c,double position){return position*c.distance+c.zShift;}
inline std::vector<bool> previewLayerVisibility(Config const& c){
    std::vector<bool> visible(c.layers,true);if(!c.perspective)return visible;
    double focal=perspectiveFocalDistance(c);
    for(int i=0;i<c.layers;++i){double position=i<int(c.positions.size())?c.positions[i]:double(i-c.below);visible[i]=layerDepth(c,position)<focal;}
    return visible;
}
struct PointDetails {double z,scale;};
inline std::optional<PointDetails> pointDetails(Config const& c,std::vector<double> const& values,int index){
    if(index<0||index>=c.layers||index>=int(values.size()))return {};
    double position=index<int(c.positions.size())?c.positions[index]:double(index-c.below);
    return PointDetails{layerDepth(c,position),values[index]};
}
inline std::vector<double> scales(Config const& c) {
    validate(c);std::vector<double> out(c.layers);
    if(c.perspective){
        double focalDistance=perspectiveFocalDistance(c);
        auto project=[&](double position){double z=layerDepth(c,position);return projectedScale(focalDistance,z);};
        double low=project(c.positions.empty()?-c.below:c.positions.front()),high=project(c.positions.empty()?c.above:c.positions.back());
        double lowTarget=!c.overrides.empty()&&c.overrides.front()>0&&c.overrides.front()<=1?c.overrides.front():low;
        double highTarget=!c.overrides.empty()&&c.overrides.back()>=1?c.overrides.back():high;
        double exponent=std::pow(2.,4*(c.bend-.5));
        for(int i=0;i<c.layers;++i){
            if(i<(int)c.overrides.size()&&c.overrides[i]>0&&!(i<(int)c.inserted.size()&&c.inserted[i]&&!(i<(int)c.manualScales.size()&&c.manualScales[i]))){out[i]=c.overrides[i];continue;}
            double raw=project(c.positions.empty()?double(i-c.below):c.positions[i]);
            if(i==0)out[i]=lowTarget;
            else if(i==c.layers-1)out[i]=highTarget;
            else if(high>low){double t=std::clamp((raw-low)/(high-low),0.,1.);out[i]=exponent==1&&lowTarget==low&&highTarget==high?raw:lowTarget+(highTarget-lowTarget)*std::pow(t,exponent);}
            else out[i]=raw;
        }
    }else{
    for(int i=0;i<c.layers;++i) out[i]=c.minimum+(c.maximum-c.minimum)*curve(double(i)/(c.layers-1),c);
    out.front()=c.minimum; out.back()=c.maximum;
    if(c.snap && c.minimum<1 && c.maximum>1){
        int k=1; for(int i=2;i<c.layers-1;++i)if(std::abs(out[i]-1)<std::abs(out[k]-1))k=i;
        double old=out[k];
        for(int i=1;i<c.layers-1;++i) {
            if(i<k) out[i]=c.minimum+(out[i]-c.minimum)*(1-c.minimum)/(old-c.minimum);
            else if(i>k) out[i]=1+(out[i]-old)*(c.maximum-1)/(c.maximum-old);
        } out[k]=1;
    }}
    for(int i=0;i<c.layers&&i<(int)c.overrides.size();++i)if(c.overrides[i]>0&&!(i<(int)c.inserted.size()&&c.inserted[i]&&!(i<(int)c.manualScales.size()&&c.manualScales[i])))out[i]=c.overrides[i];
    for(int i=0;i<c.layers&&i<(int)c.inserted.size();++i)if(c.inserted[i]&&!(i<(int)c.manualScales.size()&&c.manualScales[i])){int lo=i,hi=i;while(lo>0&&c.inserted[lo])--lo;while(hi<c.layers-1&&c.inserted[hi])++hi;if(lo!=hi){double t=(c.positions[i]-c.positions[lo])/(c.positions[hi]-c.positions[lo]);out[i]=std::lerp(out[lo],out[hi],t);}}
    for(auto value:out)if(!std::isfinite(value)||value<=0||value>1000000)throw std::runtime_error("Layer scales must be above zero and at most 1000000.");
    return out;
}
inline Config factoryConfig(){Config c;c.focal=defaultFocal;c.perspective=true;c.layers=11;c.snap=false;return c;}
inline int midpointIndex(Config const& c){
    if(c.positions.empty())return std::clamp(c.perspective?c.below:c.layers/2,0,c.layers-1);
    int middle=0;for(int i=1;i<c.layers;++i)if(std::abs(c.positions[i])<=std::abs(c.positions[middle]))middle=i;return middle;
}
inline std::map<int,int> regroupPlan(std::set<int> const& used,std::set<int> const& reserved,std::set<int> const& keep,std::vector<std::pair<int,int>> const& blocks){
    std::set<int> move;for(int id:reserved){if(id<1||id>maxGroup)throw std::runtime_error("Resolve invalid Group IDs before making room.");if(used.contains(id)&&!keep.contains(id))move.insert(id);}
    auto occupied=used;occupied.insert(reserved.begin(),reserved.end());std::map<int,int> mapping;
    auto allocate=[&](int count){for(int first=1;first+count-1<=maxGroup;++first){bool free=true;for(int j=0;j<count;++j)if(occupied.contains(first+j)){free=false;break;}if(free){for(int j=0;j<count;++j)occupied.insert(first+j);return first;}}throw std::runtime_error("There are not enough unused Group IDs to make room.");};
    for(auto [first,last]:blocks){bool overlap=false;for(int id=first;id<=last;++id)if(move.contains(id))overlap=true;if(overlap){int target=allocate(last-first+1);for(int id=first;id<=last;++id){mapping[id]=target+id-first;move.erase(id);}}}
    for(int id:move)mapping[id]=allocate(1);return mapping;
}
inline void initializeRows(Config& c){
    if(c.ids.size()==size_t(c.layers)){c.manualScales.resize(c.layers,false);return;}
    c.ids.resize(c.layers);c.positions.resize(c.layers);c.manualIDs.assign(c.layers,false);c.manualScales.assign(c.layers,false);c.inserted.assign(c.layers,false);c.overrides.assign(c.layers,0);
    for(int i=0;i<c.layers;++i){c.ids[i]=c.start+i;c.positions[i]=i-c.below;}
}
// Allocate fresh IDs without stealing occupied groups. Related edit sets may
// share layer/helper IDs, which must remain shared after the remap.
inline std::map<int,int> parallaxRegroupPlan(std::vector<Config> const& configs,std::set<int> used){
    for(auto const& c:configs){validate(c);Layout l(c);for(int i=0;i<c.layers;++i)used.insert(l.layer(i));for(int id=l.firstPoint;id<=l.camera;++id)used.insert(id);used.insert(c.spawn);}
    std::map<int,int> mapping;
    auto allocate=[&](int count){for(int first=1;first+count-1<=maxGroup;++first){bool free=true;for(int j=0;j<count;++j)if(used.contains(first+j)){free=false;break;}if(free){for(int j=0;j<count;++j)used.insert(first+j);return first;}}throw std::runtime_error("Not enough unused Group IDs remain to regroup this parallax.");};
    for(auto const& c:configs){Layout l(c);for(int i=0;i<c.layers;++i){int id=l.layer(i);if(!mapping.contains(id))mapping[id]=allocate(1);}
        bool any=false,all=true;for(int id=l.firstPoint;id<=l.camera;++id){any|=mapping.contains(id);all&=mapping.contains(id);}
        if(any&&!all)throw std::runtime_error("Overlapping helper groups cannot be regrouped safely.");
        if(!any){int first=allocate(l.camera-l.firstPoint+1);for(int id=l.firstPoint;id<=l.camera;++id)mapping[id]=first+id-l.firstPoint;}
        else for(int id=l.firstPoint;id<=l.camera;++id)if(mapping.at(id)!=mapping.at(l.firstPoint)+id-l.firstPoint)throw std::runtime_error("Helper groups must remain consecutive.");
        if(!mapping.contains(c.spawn))mapping[c.spawn]=allocate(1);
    }return mapping;
}
inline Config remapConfigGroups(Config c,std::map<int,int> const& mapping){
    initializeRows(c);Layout old(c);auto mapped=[&](int id){auto it=mapping.find(id);return it==mapping.end()?id:it->second;};
    std::optional<int> delta;bool uniform=true;for(int i=0;i<c.layers;++i)if(!c.manualIDs[i]){int d=mapped(c.ids[i])-c.ids[i];if(delta&&d!=*delta)uniform=false;else delta=d;}
    if(uniform&&delta)c.start+=*delta;else if(mapping.contains(c.start))c.start=mapped(c.start);
    for(auto& id:c.ids)id=mapped(id);c.spawn=mapped(c.spawn);c.helperStart=mapped(old.firstPoint);return c;
}
inline void resizeLayerCounts(Config& c,int above,int below,std::set<int> occupied={}){
    if(above<1||below<1||above+below>8980)throw std::runtime_error("Keep at least one layer above and below.");
    initializeRows(c);auto previous=scales(c);Layout old(c);
    if(c.focalNear<0){c.focalFloor=safeFocalMinimum(c);c.focalNear=std::max(0.,c.positions.back());for(int i=c.layers-2;i>=0;--i)if(!c.inserted[i]&&c.positions[i]<c.focalNear){c.focalStep=std::max(.0001,c.focalNear-c.positions[i]);break;}}
    for(int i=0;i<c.layers;++i)c.overrides[i]=previous[i];
    for(int id:c.ids)occupied.insert(id);occupied.insert(c.spawn);
    int helpers=(above+below+9)/9+3;for(int id=old.firstPoint;id<old.firstPoint+helpers;++id)occupied.insert(id);c.helperStart=old.firstPoint;
    auto erase=[&](int i){c.ids.erase(c.ids.begin()+i);c.positions.erase(c.positions.begin()+i);c.overrides.erase(c.overrides.begin()+i);c.manualIDs.erase(c.manualIDs.begin()+i);c.manualScales.erase(c.manualScales.begin()+i);c.inserted.erase(c.inserted.begin()+i);--c.layers;};
    while(c.above>above){int i=c.layers-1;bool original=!c.inserted[i];erase(i);if(original)--c.above;}
    while(c.below>below){bool original=!c.inserted[0];erase(0);if(original)--c.below;}
    auto add=[&](bool front){int id=0;for(int candidate=c.start;candidate<=maxGroup;++candidate)if(!occupied.contains(candidate)){id=candidate;break;}if(!id)for(int candidate=1;candidate<c.start;++candidate)if(!occupied.contains(candidate)){id=candidate;break;}if(!id)throw std::runtime_error("No unused group remains for the added layer.");occupied.insert(id);
        int index=front?0:c.layers;double position=front?std::floor(c.positions.front()-1e-8):std::ceil(c.positions.back()+1e-8);
        c.ids.insert(c.ids.begin()+index,id);c.positions.insert(c.positions.begin()+index,position);c.overrides.insert(c.overrides.begin()+index,0);c.manualIDs.insert(c.manualIDs.begin()+index,false);c.manualScales.insert(c.manualScales.begin()+index,false);c.inserted.insert(c.inserted.begin()+index,false);++c.layers;if(front)++c.below;else ++c.above;
    };
    while(c.above<above)add(false);while(c.below<below)add(true);
}
inline void shiftStart(Config& c,int start){initializeRows(c);int delta=start-c.start;for(int i=0;i<c.layers;++i)if(!c.manualIDs[i])c.ids[i]+=delta;c.start=start;}
inline std::string layerLabel(Config const& c,int index){
    int ordinal=0;for(int i=0;i<=index;++i)if(!c.inserted[i])++ordinal;
    if(!c.inserted[index])return std::to_string(ordinal);
    int lo=index-1,hi=index+1;while(lo>=0&&c.inserted[lo])--lo;while(hi<c.layers&&c.inserted[hi])++hi;
    double left=lo>=0?c.positions[lo]:c.positions[hi]-1,right=hi<c.layers?c.positions[hi]:left+1;
    return number(ordinal+(c.positions[index]-left)/(right-left));
}
inline void migratePerspective(Config& c,std::vector<double> const& saved){
    initializeRows(c);if(c.perspective)return;c.below=c.layers/2;c.above=c.layers-1-c.below;
    for(int i=0;i<c.layers;++i)c.positions[i]=i-c.below;
    c.perspective=true;c.overrides=saved;c.snap=false;
}
inline void restoreCurveDefaults(Config& target,Config const& defaults){
    initializeRows(target);
    double strength=focalSliderValue(std::clamp(defaults.focal,minimumFocal,1.),defaults);
    target.distance=std::clamp(std::round(defaults.distance*10)/10,1.,30.);
    target.zShift=std::clamp(defaults.zShift,minimumZShift,maximumZShift);
    target.focalStrength=defaults.focalStrength;target.focalReference=defaults.focalReference;target.focalNear=defaults.focalNear;target.focalFloor=defaults.focalFloor;target.focalStep=defaults.focalStep;
    target.focal=focalFromSlider(strength,target);
    target.overrides.assign(target.layers,0);target.manualScales.assign(target.layers,false);
}
inline void insertLayer(Config& c,int interval){
    if(c.layers>=8996)throw std::runtime_error("The available layer/group range is full.");
    initializeRows(c);if(interval<0||interval>=c.layers-1)throw std::runtime_error("Choose two neighbouring layers.");
    // Integer depth slots belong to original layers; fill a deleted slot first.
    double left=c.positions[interval],right=c.positions[interval+1],restored=std::floor(left+1e-8)+1;
    if(restored<right-1e-8&&restored!=0){
        auto previous=scales(c);int index=interval+1,id=c.start+int(restored)+c.below;
        for(int j=0;j<c.layers;++j)if(!c.inserted[j]&&!c.manualIDs[j]){id=c.ids[j]+int(std::round(restored-c.positions[j]));break;}
        c.ids.insert(c.ids.begin()+index,id);c.positions.insert(c.positions.begin()+index,restored);c.overrides.insert(c.overrides.begin()+index,0);c.manualIDs.insert(c.manualIDs.begin()+index,false);c.manualScales.insert(c.manualScales.begin()+index,false);c.inserted.insert(c.inserted.begin()+index,false);++c.layers;if(restored<0)++c.below;else ++c.above;
        if(!c.perspective)for(int j=0;j<c.layers;++j)c.overrides[j]=j==index?std::lerp(previous[interval],previous[interval+1],(restored-left)/(right-left)):previous[j<index?j:j-1];
        return;
    }
    auto old=scales(c);int lo=interval,hi=interval+1;while(lo>0&&c.inserted[lo])--lo;while(hi<c.layers-1&&c.inserted[hi])++hi;
    int count=hi-lo;if(count>9)throw std::runtime_error("At most nine inserted layers fit in one interval.");
    int originalIndex=0;for(int i=0;i<=lo;++i)if(!c.inserted[i])++originalIndex;
    // Preserve every existing value. Only inserted samples are redistributed
    // evenly between the two original endpoints.
    c.ids.insert(c.ids.begin()+hi,0);c.positions.insert(c.positions.begin()+hi,0);c.overrides.insert(c.overrides.begin()+hi,0);c.manualIDs.insert(c.manualIDs.begin()+hi,false);c.manualScales.insert(c.manualScales.begin()+hi,false);c.inserted.insert(c.inserted.begin()+hi,true);++c.layers;++hi;
    if(!c.perspective)for(int i=0;i<c.layers;++i)if(i!=hi-1)c.overrides[i]=old[i<hi-1?i:i-1];
    for(int i=lo+1;i<hi;++i){double t=double(i-lo)/(hi-lo);c.positions[i]=std::lerp(c.positions[lo],c.positions[hi],t);c.overrides[i]=std::lerp(old[lo],old[hi-1],t);
        if(!c.manualIDs[i])c.ids[i]=1000+originalIndex*10+(int)std::round(t*10);}
}
inline std::string base64(std::string const& input){
    constexpr char chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";std::string out;unsigned value=0;int bits=-6;
    for(unsigned char ch:input){value=(value<<8)|ch;bits+=8;while(bits>=0){out+=chars[(value>>bits)&63];bits-=6;}}
    if(bits>-6)out+=chars[((value<<8)>>(bits+8))&63];while(out.size()%4)out+='=';return out;
}
inline std::string unbase64(std::string const& input){
    std::string out,chars="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";unsigned value=0;int bits=-8;
    for(char ch:input){if(ch=='-')ch='+';else if(ch=='_')ch='/';auto index=chars.find(ch);if(index==std::string::npos)break;value=(value<<6)|unsigned(index);bits+=6;if(bits>=0){out+=char((value>>bits)&255);bits-=8;}}return out;
}
inline std::string encodeConfig(Config const& c){
    std::ostringstream s;s<<std::setprecision(17)<<"PRLN30 "<<c.layers<<' '<<c.start<<' '<<c.spawn<<' '<<c.minimum<<' '<<c.maximum<<' '<<c.cx<<' '<<c.cy<<' '<<c.fade<<' '<<c.rate<<' '<<c.snap<<' '<<c.easing<<' '<<c.perspective<<' '<<c.above<<' '<<c.below<<' '<<c.helperStart<<' '<<c.distance<<' '<<c.focal<<' '<<c.bend;
    for(int i=0;i<c.layers;++i)s<<' '<<(c.ids.empty()?c.start+i:c.ids[i])<<' '<<(c.positions.empty()?double(i-c.below):c.positions[i])<<' '<<(i<(int)c.overrides.size()?c.overrides[i]:0)<<' '<<(i<(int)c.manualIDs.size()&&c.manualIDs[i])<<' '<<(i<(int)c.inserted.size()&&c.inserted[i])<<' '<<(i<(int)c.manualScales.size()&&c.manualScales[i]);
    s<<" PV1 "<<c.flipZ<<' '<<std::quoted(c.previewState)<<" Z1 "<<c.zShift<<' '<<c.focalReference<<" F1 "<<c.focalNear<<' '<<c.focalFloor<<' '<<c.focalStep<<" S1 "<<c.focalStrength;
    return base64(s.str());
}
inline std::optional<Config> decodeConfig(std::string const& text){
    Config c;std::istringstream s(unbase64(text));std::string prefix;s>>prefix;if(prefix!="PRLN30")return {};
    s>>c.layers>>c.start>>c.spawn>>c.minimum>>c.maximum>>c.cx>>c.cy>>c.fade>>c.rate>>c.snap>>c.easing>>c.perspective>>c.above>>c.below>>c.helperStart>>c.distance>>c.focal>>c.bend;
    if(!s||c.layers<1||c.layers>8996)return {};initializeRows(c);
    for(int i=0;i<c.layers;++i){bool manual,inserted,scale;s>>c.ids[i]>>c.positions[i]>>c.overrides[i]>>manual>>inserted>>scale;if(!s)return {};c.manualIDs[i]=manual;c.inserted[i]=inserted;c.manualScales[i]=scale;}
    c.focalReference=c.distance; // Old rigs calibrated focal distance using their saved spacing.
    std::string extension;if(s>>extension){if(extension!="PV1"||!(s>>c.flipZ>>std::quoted(c.previewState))||c.previewState.size()>65536)return {};
        if(s>>extension){if(extension!="Z1"||!(s>>c.zShift>>c.focalReference))return {};if(s>>extension){if(extension!="F1"||!(s>>c.focalNear>>c.focalFloor>>c.focalStep)||!std::isfinite(c.focalNear)||!std::isfinite(c.focalFloor)||c.focalNear< -1||c.focalFloor< -1||c.focalFloor>1||!std::isfinite(c.focalStep)||c.focalStep<=0)return {};if(s>>extension){if(extension!="S1"||!(s>>c.focalStrength))return {};}}}}

    try{scales(c);}catch(...){return {};}return c;
}
inline Object configObject(Config const& c,double x,double y){return {{1,"914"},{2,number(x)},{3,number(y-15)},{31,encodeConfig(c)},{32,"0.001"},{57,std::to_string(c.spawn)},{135,"1"},{155,"1"}};}
inline bool isConfigMetadata(Object const& o){
    if(integer(o,1)!=914||!o.contains(31))return false;
    auto text=unbase64(o.at(31));return text.starts_with("PRLN30 ")||text.starts_with("PRLNP1 ");
}
inline std::vector<Object> configObjects(Config const& c,double x,double y){
    auto encoded=encodeConfig(c);std::vector<Object> out;size_t count=(encoded.size()+499)/500;
    for(size_t i=0;i<count;++i){auto o=configObject(c,x,y);o[31]=base64("PRLNP1 "+std::to_string(c.spawn)+" "+std::to_string(i)+" "+std::to_string(count)+" "+encoded.substr(i*500,500));out.push_back(o);}return out;
}
inline std::map<int,Config> readConfigObjects(std::vector<Object> const& objects){
    std::map<int,Config> result;std::map<int,std::map<int,std::string>> parts;std::map<int,int> counts;std::set<int> invalid;
    for(auto const& o:objects){if(!isConfigMetadata(o))continue;if(auto c=decodeConfig(o.at(31))){result[c->spawn]=*c;continue;}
        std::istringstream s(unbase64(o.at(31)));std::string tag,part;int spawn,index,count;
        if(s>>tag>>spawn>>index>>count>>part&&tag=="PRLNP1"&&spawn>0&&spawn<=maxGroup&&count>0&&count<10000&&index>=0&&index<count){
            if(part.size()>500||(counts.contains(spawn)&&counts[spawn]!=count)||(parts[spawn].contains(index)&&parts[spawn][index]!=part)){invalid.insert(spawn);continue;}
            parts[spawn][index]=part;counts[spawn]=count;}}
    for(auto const& [spawn,items]:parts){if(invalid.contains(spawn)||items.size()!=size_t(counts[spawn]))continue;std::string joined;bool complete=true;
        for(int i=0;i<counts[spawn];++i){auto piece=items.find(i);if(piece==items.end()){complete=false;break;}joined+=piece->second;}
        if(complete)if(auto c=decodeConfig(joined);c&&c->spawn==spawn)result[spawn]=*c;}return result;
}
// Recover old truncated metadata using the actual trigger rows as the authority.
inline std::optional<Config> recoverTruncatedConfig(Object const& metadata,std::vector<Object> entries){
    if(!isConfigMetadata(metadata))return {};std::istringstream s(unbase64(metadata.at(31)));std::string tag;Config c;
    s>>tag>>c.layers>>c.start>>c.spawn>>c.minimum>>c.maximum>>c.cx>>c.cy>>c.fade>>c.rate>>c.snap>>c.easing>>c.perspective>>c.above>>c.below>>c.helperStart>>c.distance>>c.focal>>c.bend;
    if(!s||tag!="PRLN30"||c.layers!=int(entries.size())||c.layers<1||c.layers>8996)return {};initializeRows(c);
    std::sort(entries.begin(),entries.end(),[](auto const& a,auto const& b){return real(a,3)!=real(b,3)?real(a,3)>real(b,3):real(a,2)<real(b,2);});
    for(int i=0;i<c.layers;++i){int id;double position,value;bool manual,inserted,scale;if(s>>id>>position>>value>>manual>>inserted>>scale){c.positions[i]=position;c.manualIDs[i]=manual;c.inserted[i]=inserted;c.manualScales[i]=scale;}
        c.ids[i]=integer(entries[i],51);c.overrides[i]=real(entries[i],233,1);}
    c.focalReference=c.distance;try{scales(c);}catch(...){return {};}return c;
}
inline int unusedSpawn(std::set<int> const& used, int from=9999) {
    for(int id=std::min(from,maxGroup);id>=1;--id) if(!used.contains(id))return id;
    throw std::runtime_error("No unused activation group remains.");
}
inline Object trigger(int id, int spawn, double x, double y) {
    return {{1,std::to_string(id)},{2,number(x)},{3,number(y)},{36,"1"},{57,std::to_string(spawn)},
        {62,"1"},{87,"1"},{64,"1"},{67,"1"},{96,"1"}};
}
inline Object spawnTrigger(int gid,double x,double y){
    return {{1,"1268"},{2,number(x)},{3,number(y)},{36,"1"},{51,std::to_string(gid)},{64,"1"},{67,"1"},{96,"1"}};
}
constexpr int rigMarkerID=3646;
inline Object rigMarker(int rigSpawn,double spawnX,double spawnY){
    return {{1,std::to_string(rigMarkerID)},{2,number(spawnX+30)},{3,number(spawnY)},
        {57,std::to_string(rigSpawn)},{155,"1"}};
}
inline bool isRigMarker(Object const& object,int rigSpawn){
    if(integer(object,1)!=rigMarkerID)return false;
    auto groups=object.find(57);if(groups==object.end())return false;
    std::istringstream stream(groups->second);std::string group;
    while(std::getline(stream,group,'.')){
        if(auto id=parseInteger(group,true);id&&*id==rigSpawn)return true;
    }return false;
}
inline std::vector<double> transitionValues(std::vector<double> const& from,std::vector<double> const& to,double blend){auto result=to;for(size_t i=0;i<result.size()&&i<from.size();++i)result[i]=std::lerp(from[i],to[i],blend);return result;}
struct RGB {double r=255,g=255,b=255;};
inline constexpr RGB factoryNearColor{255,90,0},factoryFarColor{255,0,11},factoryBackgroundColor{40,125,255};
struct HSV {double h=0,s=0,v=0;};
inline HSV rgbHSV(RGB c){double r=c.r/255,g=c.g/255,b=c.b/255,m=std::max({r,g,b}),n=std::min({r,g,b}),d=m-n,h=0;
    if(d>1e-12){if(m==r)h=60*std::fmod((g-b)/d,6.);else if(m==g)h=60*((b-r)/d+2);else h=60*((r-g)/d+4);if(h<0)h+=360;}
    return {h,m>0?d/m:0,m};}
inline RGB gradientRGB(RGB a, RGB b, double t) {
    if (t <= 0) return a;
    if (t >= 1) return b;
    auto from = rgbHSV(a);
    auto to = rgbHSV(b);
    if (from.s < 1e-9) from.h = to.h;
    if (to.s < 1e-9) to.h = from.h;

    const double hue = std::fmod(from.h + t * std::remainder(to.h - from.h, 360.) + 360., 360.) / 60.;
    const double saturation = std::lerp(from.s, to.s, t);
    const double value = std::lerp(from.v, to.v, t);
    const double chroma = value * saturation;
    const double secondary = chroma * (1. - std::abs(std::fmod(hue, 2.) - 1.));
    const double offset = value - chroma;
    const RGB sectors[] = {
        {chroma, secondary, 0}, {secondary, chroma, 0}, {0, chroma, secondary},
        {0, secondary, chroma}, {secondary, 0, chroma}, {chroma, 0, secondary}
    };
    const auto rgb = sectors[int(hue)];
    return {255. * (rgb.r + offset), 255. * (rgb.g + offset), 255. * (rgb.b + offset)};
}
inline RGB layerRGB(RGB a, RGB b, int index, int count) {
    return gradientRGB(a, b, count <= 1 ? 0. : 1. - double(index)/(count-1));
}
inline std::string hsvAdjustment(RGB base,RGB target){auto a=rgbHSV(base),b=rgbHSV(target);return number(std::remainder(b.h-a.h,360.))+"a"+number(b.s-a.s)+"a"+number(b.v-a.v)+"a1a1";}
struct TestStyle {int objectID=211;RGB first=factoryNearColor,last=factoryFarColor,base{};bool flipZ=false;double scale=1,warpX=1,warpY=1,rotation=0;};
inline double nearestGridCentre(double value){return std::floor(value/30.)*30.+15.;}
inline std::vector<Object> testObjects(Config const& c,double x,double y,TestStyle const* style=nullptr){
    validate(c);x=nearestGridCentre(x);y=nearestGridCentre(y);Layout layout(c);std::vector<Object> out;
    for(int i=0;i<c.layers;++i){
        int gid=layout.layer(i);
        out.push_back({{1,"211"},{2,number(x)},{3,number(y)},{21,"1011"},
            {24,"3"},{25,std::to_string(gid)},{57,std::to_string(gid)},
            {41,"1"},{43,"0a1a"+number(-1.+double(i)/std::max(1,c.layers-1))+"a0a1"}});
        if(style){auto& o=out.back();o[1]=std::to_string(style->objectID);o[21]="1004";o[22]="1004";o[25]=std::to_string(style->flipZ?c.layers-i:i+1);o[32]=number(style->scale);
            if(style->warpX!=1||style->warpY!=1){o.erase(32);o[128]=number(style->scale*style->warpX);o[129]=number(style->scale*style->warpY);}
            if(style->rotation!=0)o[6]=number(style->rotation);
            o[41]="1";o[42]="1";o[43]=o[44]=hsvAdjustment(style->base,layerRGB(style->first,style->last,i,c.layers));}
    }return out;
}
inline void colourAreaTrigger(Object& o,Config const& c,int index,std::vector<bool> const& visible,int midpoint){
    for(int key:{21,22,41,42,43,44})o.erase(key);std::optional<RGB> tint;
    if(!visible[index])tint=index==midpoint?RGB{180,80,255}:RGB{255,51,51};else if(index==midpoint)tint=RGB{102,255,51};else if(index<int(c.inserted.size())&&c.inserted[index])tint=RGB{255,153,26};
    if(tint){o[21]=o[22]="1011";o[41]=o[42]="1";o[43]=o[44]=hsvAdjustment({255,255,255},*tint);}
}
inline std::vector<Object> generate(Config const& c,double x,double y) {
    auto values=scales(c);auto visible=previewLayerVisibility(c);int midpoint=midpointIndex(c);Layout l(c);std::vector<Object> out{spawnTrigger(c.spawn,x,y)};
    auto follow=trigger(3016,c.spawn,x,y-60); follow[51]=std::to_string(l.bl); follow[201]="1";out.push_back(follow);
    // Exact reference helper objects: corner 3815, camera 3891, vanishing points 3908.
    out.push_back({{1,"3815"},{2,number(x-30)},{3,number(y-52.5)},{6,"90"},{21,"1"},{24,"3"},{25,"9"},
        {57,std::to_string(l.bl)},{274,"+"+std::to_string(l.bl)},{128,"0.25"},{129,"0.25"},{135,"1"},{64,"1"},{67,"1"},{96,"1"}});
    out.push_back({{1,"3891"},{2,number(x-30)},{3,number(y-67.5)},{24,"11"},{25,"9999"},
        {57,std::to_string(l.move)+"."+std::to_string(l.camera)+"."+std::to_string(l.bl)},
        {274,"+"+std::to_string(l.camera)},{128,"0.25"},{129,"0.25"},{135,"1"}});
    for(int j=0;j<2;++j){
        auto o=trigger(3006,c.spawn,x+30+j*30,y-60);
        o[10]="0.5";o[51]=std::to_string(l.move);o[222]="3000";o[225]=std::to_string(l.move+j);
        o[218]=j?"0":"-3000";o[243]="2";o[249]="2";o[263]="1";o[264]="1";
        o[276]="1";o[287]="1";o[538]=j?"-4":"-3";out.push_back(o);
    }
    for(int p=0;p<l.points;++p){
        double py=y-120-p*45;
        auto f=trigger(3016,c.spawn,x,py);f[51]=std::to_string(l.firstPoint+p);
        f[71]=std::to_string(l.camera);f[365]="59";out.push_back(f);
        std::string groups;for(int i=p*9;i<std::min(c.layers,p*9+9);++i)groups+=std::to_string(l.layer(i))+".";
        groups+=std::to_string(l.firstPoint+p);
        std::string parents;std::istringstream groupStream(groups);std::string group;
        while(std::getline(groupStream,group,'.')){if(!parents.empty())parents+='.';parents+='+'+group;}
        out.push_back({{1,"3908"},{2,number(x-30)},{3,number(py)},{5,"1"},{21,"3"},{24,"11"},{25,std::to_string(p+1)},
            {57,groups},{274,parents},{41,"1"},{43,hsvAdjustment({255,255,255},{double(l.points<=1?0:255.*(l.points-1-p)/(l.points-1)),0,0})},{64,"1"},{67,"1"},{96,"1"},{128,"0.25"},{129,"0.25"},{135,"1"}});
    }
    for(int i=0;i<c.layers;++i){
        auto o=trigger(3008,c.spawn,x+37.5+(i%9)*15,y-120-(i/9)*45);
        colourAreaTrigger(o,c,i,visible,midpoint);
        o[10]="0.5";o[51]=std::to_string(l.layer(i));o[71]=std::to_string(l.point(i));
        o[128]="0.25";o[222]="2999997";o[225]=std::to_string(l.layer(i));
        o[233]=number(values[i]);o[235]=number(values[i]);o[243]="2";o[249]="2";o[263]="1";o[264]="1";o[539]="1";out.push_back(o);
    }out.push_back(rigMarker(c.spawn,x,y));if(!c.ids.empty()){auto metadata=configObjects(c,x,y);out.insert(out.end(),metadata.begin(),metadata.end());}return out;
}
inline std::vector<Object> generateEdit(Config const& c,double x,double y) {
    auto values=scales(c);auto visible=previewLayerVisibility(c);int midpoint=midpointIndex(c);Layout l(c);std::vector<Object> out{spawnTrigger(c.spawn,x+30,y)};
    for(int i=0;i<c.layers;++i){
        auto o=trigger(3013,c.spawn,x+22.5+(i%9)*15,y-60-(i/9)*60);o[128]="0.25";colourAreaTrigger(o,c,i,visible,midpoint);
        o[51]=std::to_string(l.layer(i));o[355]="1";
        // GD uses -99 as 'leave unchanged' for Area Edit numeric fields.
        for(int key : {218,219,220,221,222,223,231,232,233,234,235,236,237,238,239,240,252,253,263,264,265,270,271,275,282,285,286,288}) o[key]="-99";
        o[10]=number(c.fade);o[242]=std::to_string(c.easing);o[243]=number(c.rate);o[249]="2";
        o[233]=number(values[i]);o[235]=number(values[i]);
        out.push_back(o);
    }return out;
}
struct SavedEditSet {Config config;std::vector<double> values;};
inline std::optional<SavedEditSet> recoverEditSet(Config base,std::vector<Object> entries){
    if(entries.size()!=base.layers)return {};
    Layout layout(base);
    std::map<int,int> layerOrder;
    for(int i=0;i<base.layers;++i)layerOrder.emplace(layout.layer(i),i);
    std::sort(entries.begin(),entries.end(),[&](auto const&a,auto const&b){
        auto order=[&](int id){auto found=layerOrder.find(id);return found==layerOrder.end()?base.layers:found->second;};
        return order(integer(a,51))<order(integer(b,51));
    });
    SavedEditSet result;result.config=base;
    result.config.fade=real(entries.front(),10,.5);result.config.easing=integer(entries.front(),242);result.config.rate=real(entries.front(),243,2);
    for(int i=0;i<base.layers;++i){auto const&o=entries[i];double value=real(o,233,-99);
        if(integer(o,1)!=3013||integer(o,355)!=1||integer(o,51)!=layout.layer(i)||!std::isfinite(value)||value<=0||std::abs(value-real(o,235,-99))>1e-5)return {};
        if(std::abs(real(o,10,.5)-result.config.fade)>1e-5||integer(o,242)!=result.config.easing||std::abs(real(o,243,2)-result.config.rate)>1e-5)return {};
        result.values.push_back(value);
    }
    if(base.ids.empty()&&!std::is_sorted(result.values.begin(),result.values.end()))return {};
    result.config.minimum=result.values.front();result.config.maximum=result.values.back();
    try{validate(result.config);}catch(...){return {};}
    return result;
}
inline bool hasGroup(Object const& object,int group){
    auto found=object.find(57);if(found==object.end())return false;
    std::istringstream stream(found->second);std::string item;
    while(std::getline(stream,item,'.'))if(auto id=parseInteger(item,true);id&&*id==group)return true;
    return false;
}
// Native text objects stay outside GameObject's sprite children and save normally.
inline Object rigNumber(int spawn,int index,double cogX,double cogY){
    return {{1,"914"},{2,number(cogX)},{3,number(cogY)},{31,base64(std::to_string(index))},
        {32,"0.4"},{57,std::to_string(spawn)},{135,"1"},{155,"1"},{24,"9"},{25,"100"}};
}
inline bool isRigNumberText(Object const& object){
    if(integer(object,1)!=914||integer(object,135)!=1||std::abs(real(object,128,real(object,32,1))-.4)>1e-6||std::abs(real(object,129,real(object,32,1))-.4)>1e-6||!object.contains(31))return false;
    auto text=unbase64(object.at(31));return !text.empty()&&std::all_of(text.begin(),text.end(),[](char c){return c>='0'&&c<='9';});
}
inline bool isRigNumber(Object const& object,int spawn){
    return hasGroup(object,spawn)&&isRigNumberText(object);
}
inline Object areaScaleGroupLabel(int spawn,int gid,double x,double y){
    return {{1,"914"},{2,number(x)},{3,number(y)},{31,base64(std::to_string(gid))},
        {32,"0.25"},{51,std::to_string(gid)},{57,std::to_string(spawn)},{135,"1"},{155,"1"},{24,"9"},{25,"100"}};
}
inline bool isAreaScaleGroupLabel(Object const& object,int spawn,int gid){
    if(integer(object,1)!=914||integer(object,51)!=gid||!hasGroup(object,spawn)||!object.contains(31))return false;
    if(std::abs(real(object,128,real(object,32,1))-.25)>1e-6||std::abs(real(object,129,real(object,32,1))-.25)>1e-6)return false;
    return unbase64(object.at(31))==std::to_string(gid);
}
inline bool belongsToEditSet(Object const& object,Config const& set){
    int type=integer(object,1);
    if(type==1268)return integer(object,51)==set.spawn;
    if(type==rigMarkerID)return hasGroup(object,set.spawn);
    if(isRigNumber(object,set.spawn))return true;
    if(type==914){Layout layout(set);for(int i=0;i<set.layers;++i)if(isAreaScaleGroupLabel(object,set.spawn,layout.layer(i)))return true;}
    if(type==914&&hasGroup(object,set.spawn)&&isConfigMetadata(object))return true;
    if(type!=3013||!hasGroup(object,set.spawn)||integer(object,355)!=1)return false;
    Layout layout(set);
    for(int i=0;i<set.layers;++i)if(integer(object,51)==layout.layer(i))return true;return false;
}
inline bool belongsToBaseRig(Object const& object,Config const& rig){
    int type=integer(object,1),target=integer(object,51);
    if(type==1268)return target==rig.spawn;
    if(type==rigMarkerID)return hasGroup(object,rig.spawn);
    if(isRigNumber(object,rig.spawn))return true;
    if(type!=914&&type!=3815&&type!=3891&&type!=3908&&type!=3008&&type!=3016&&type!=3006)return false;
    Layout layout(rig);
    if(type==914){for(int i=0;i<rig.layers;++i)if(isAreaScaleGroupLabel(object,rig.spawn,layout.layer(i)))return true;}
    if(type==914&&hasGroup(object,rig.spawn)&&isConfigMetadata(object))return true;
    if(type==3815)return hasGroup(object,layout.bl);
    if(type==3891)return hasGroup(object,layout.camera)&&hasGroup(object,layout.move);
    if(type==3908){for(int group=layout.firstPoint;group<layout.bl;++group)if(hasGroup(object,group))return true;return false;}
    if(!hasGroup(object,rig.spawn))return false;
    if(type==3008){for(int i=0;i<rig.layers;++i)if(target==layout.layer(i)&&integer(object,225)==target)return true;return false;}
    if(type==3016)return target==layout.bl||(target>=layout.firstPoint&&target<layout.bl);
    if(type==3006)return target==layout.move&&(integer(object,225)==layout.move||integer(object,225)==layout.camera);
    return false;
}
inline double ease(double t,int kind){
    t=std::clamp(t,0.,1.);
    switch(kind){
      case 1:return t<.5?2*t*t:1-std::pow(-2*t+2,2)/2;
      case 2:return t*t;
      case 3:return 1-(1-t)*(1-t);
      case 13:return (1-std::cos(3.141592653589793*t))/2;
      case 14:return 1-std::cos(t*3.141592653589793/2);
      case 15:return std::sin(t*3.141592653589793/2);
      default:return t;
    }
}
}
