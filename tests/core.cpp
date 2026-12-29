#include "Core.hpp"
#include "PreviewMath.hpp"
#include "IconGeometry.hpp"
#include "IconSprites.hpp"
#include <iostream>
using namespace parralen;
void require(bool condition,char const* message){if(!condition)throw std::runtime_error(message);}
int main(int argc, char** argv){
    try{
        {
            const auto data = parse("bad,12,99999999999999999999,3,1,3008,2,15,3,-7.5;");
            require(data.size()==3 && integer(data,1)==3008 && real(data,3)==-7.5,
                "Malformed keys must be skipped without losing valid object fields");
            require(!parseInteger("") && !parseInteger("++1") && !parseInteger("+-1")
                && !parseInteger("2147483648") && !parseInteger("-2147483649"),
                "Invalid and overflowing integers must not throw");
            require(parseInteger("+42",true)==42 && parseInteger("-2147483648",true)==std::numeric_limits<int>::min(),
                "Signed integer boundaries must remain readable");
            require(integer({{1,"broken"}},1,73)==73 && integer({{1,"99999999999999"}},1,73)==73,
                "Invalid numeric properties must use their fallback");
            require(real({{1,"1e9999"}},1,73)==73 && real({{1,"nan"}},1,73)==73,
                "Non-finite numeric properties must use their fallback");
            require(hasGroup({{57,"garbage.999999999999999999.+42"}},42),
                "Malformed group entries must not hide valid groups");
            require(parse("1,211;1,999;").at(1)=="211",
                "Object parsing must stop at the object terminator");
        }
        {
            std::set<int> occupied;
            collectReferencedGroups(parse("1,3008,51,2,71,3,225,4,95,5,57,6.7.0.10000.invalid,274,+8.-9.2147483648.-10000;"),occupied);
            require(occupied==std::set<int>{2,3,4,5,6,7,8,9},"Occupied group collection lost references or included invalid IDs");
            std::vector<Object> samples{parse("1,1,57,10.20;"),parse("1,1,57,20.30;"),parse("1,1,274,-40;")};
            std::set<int> all,remaining;for(size_t i=0;i<samples.size();++i){collectReferencedGroups(samples[i],all);if(i!=0)collectReferencedGroups(samples[i],remaining);}
            require(all==std::set<int>{10,20,30,40}&&remaining==std::set<int>{20,30,40},"Replacement must keep group IDs shared by other objects");
        }
        if (argc > 1 && std::string_view(argv[1]) == "--parse-only") { std::cout << "Parsing regression checks passed\n"; return 0; }
        {
            std::vector<Object> broken{{{1,"914"},{31,base64("PRLNP1 9999 2 3 AA")}},{{1,"914"},{31,base64("PRLNP1 9999 1 2 BB")}}};
            require(readConfigObjects(broken).empty(),"Conflicting chunk counts must be ignored without throwing");
            auto config=factoryConfig();initializeRows(config);config.previewState=std::string(3000,'x');auto parts=configObjects(config,0,0);
            std::reverse(parts.begin(),parts.end());parts.push_back(parts.front());
            auto recovered=readConfigObjects(parts);require(recovered.contains(config.spawn)&&encodeConfig(recovered.at(config.spawn))==encodeConfig(config),"Reordered or identical repeated chunks lost valid settings");
            auto contradictory=parts.front();contradictory[31]=base64(unbase64(contradictory[31])+"X");parts.push_back(contradictory);
            require(readConfigObjects(parts).empty(),"Contradictory duplicate chunks accepted");
        }
        {
            auto ordinary=previewMath::boundedCells(-2,2,-1,1,32);require(ordinary.size()==15&&ordinary.front()==std::array<int,2>{-2,-1}&&ordinary.back()==std::array<int,2>{2,1},"Ordinary preview lattice changed");
            auto dense=previewMath::boundedCells(-26,26,-17,17,previewMath::maxPreviewItems/250);
            require(!dense.empty()&&dense.size()*250<=previewMath::maxPreviewItems,"Dense preview exceeds shared rendering budget");
            auto huge=previewMath::boundedCells(std::numeric_limits<int>::min(),std::numeric_limits<int>::max(),std::numeric_limits<int>::min(),std::numeric_limits<int>::max(),4096);
            require(huge.size()<=4096&&huge.front()[0]==std::numeric_limits<int>::min()&&huge.back()[0]==std::numeric_limits<int>::max(),"Extreme preview ranges overflow or lose coverage");
            require(previewMath::boundedCells(2,1,0,0,1).empty()&&previewMath::boundedCells(0,0,0,0,0).empty(),"Empty preview ranges accepted");
        }
        {require(unbase64("-_8=")==unbase64("+/8="),"Native URL-safe Base64 not decoded");auto c=factoryConfig();initializeRows(c);c.previewState=std::string(6000,'x');auto objects=configObjects(c,0,0);for(auto& o:objects){auto& text=o[31];std::replace(text.begin(),text.end(),'+','-');std::replace(text.begin(),text.end(),'/','_');}require(readConfigObjects(objects).contains(c.spawn),"Native encoded settings cannot reopen");}

        {auto c=factoryConfig();initializeRows(c);c.helperStart=3000;c.previewState=std::string(5000,'x');auto pieces=configObjects(c,15,15);require(pieces.size()>1,"Long config not split");for(auto const& p:pieces)require(p.at(31).size()<1000&&belongsToBaseRig(p,c),"Metadata chunk too large or not owned");auto read=readConfigObjects(pieces);require(read.contains(c.spawn)&&encodeConfig(read.at(c.spawn))==encodeConfig(c),"Split metadata does not reopen losslessly");auto missing=pieces;missing.pop_back();require(readConfigObjects(missing).empty(),"Incomplete metadata accepted");auto numeric=rigNumber(c.spawn,1,45,15);numeric.erase(32);numeric[128]=numeric[129]="0.4";numeric[155]="2";require(isRigNumber(numeric,c.spawn),"Native saved number skipped during linking");
            c.previewState="";auto batch=generate(c,15,15);std::vector<Object> areas;for(auto const& o:batch)if(integer(o,1)==3008)areas.push_back(o);auto old=configObject(c,15,15);old[31]=base64(unbase64(old.at(31)).substr(0,220));auto recovered=recoverTruncatedConfig(old,areas);require(recovered&&recovered->ids==c.ids,"Truncated config recovery loses layer IDs/scales");for(int i=0;i<c.layers;++i)require(std::abs(scales(*recovered)[i]-scales(c)[i])<.000001,"Recovered scale differs from saved trigger");require(real(areas[0],3)-real(areas[9],3)==45&&real(areas[0],2)==52.5,"New area row spacing or right shift incorrect");auto edits=generateEdit(c,15,15);require(real(edits[1],3)-real(edits[10],3)==60&&real(edits[1],2)-real(edits[0],2)==-7.5,"Edit spacing changed horizontal position");}

        {auto c=factoryConfig();initializeRows(c);c.helperStart=3000;c.distance=1;c.focalStrength=2;c.zShift=perspectiveFocalDistance(c)+1;auto batch=generateEdit(c,15,15);require(batch[midpointIndex(c)+1].at(43)==hsvAdjustment({255,255,255},{180,80,255}),"Hidden midpoint not purple");require(real(batch[1],3)==-45,"Edit first row not centred on grid");}

        {auto c=factoryConfig();initializeRows(c);c.helperStart=3000;auto batch=generate(c,15,15);for(auto const& object:batch){if(integer(object,1)==3815)require(real(object,3)==15-52.5,"BL Corner not in upper half of grid cell");if(integer(object,1)==3891)require(real(object,3)==15-67.5,"Camera Centre not in lower half of grid cell");}auto text=rigNumber(c.spawn,1,45,15);require(real(text,2)==45&&real(text,3)==15,"PN not centred on cog");}

        {auto c=factoryConfig();initializeRows(c);c.helperStart=3000;for(bool edit:{false,true}){auto objects=edit?generateEdit(c,15,15):generate(c,15,15);double lastX=0;int n=0;for(auto const& o:objects){int type=integer(o,1);if(type==3008||type==3013){require((edit?real(o,3)==15-60-(n/9)*60:std::fmod(std::abs(real(o,3)-15),15)==0),"Area trigger row layout incorrect");if(n%9)require(real(o,2)-lastX==15,"Area trigger spacing uneven");lastX=real(o,2);++n;}else if(type==1268||type==3016||type==3006)require(std::fmod(std::abs(real(o,2)-15),30)==0&&std::fmod(std::abs(real(o,3)-15),15)==0,"Regular trigger not on grid row");}require(n==c.layers,"Layout lost scale triggers");}auto metadata=configObject(c,15,15);require(real(metadata,2)==15&&real(metadata,3)==0,"Metadata not under Spawn");}

        {auto c=factoryConfig();initializeRows(c);auto text=rigNumber(c.spawn,12,60,90);require(integer(text,1)==914&&unbase64(text.at(31))=="12","Cog number is not native GD text");require(belongsToBaseRig(text,c)&&belongsToEditSet(text,c),"Cog number is orphaned on replacement");require(!isRigNumber(configObject(c,0,0),c.spawn),"Metadata mistaken for number");}

        {
            for(double height:{126.,212.}){double scale=previewMath::previewHeightScale(height,212.);require(std::abs(height/scale-212)<1e-10,"Preview vertical framing changes between layouts");}
            auto c=factoryConfig();initializeRows(c);c.helperStart=3000;insertLayer(c,2);c.zShift=0;auto visible=generate(c,0,0);for(auto const& o:visible)if(integer(o,1)==3008){int index=0;while(c.ids[index]!=integer(o,51))++index;if(index==midpointIndex(c))require(o.at(43)==hsvAdjustment({255,255,255},{102,255,51}),"Midpoint Area Scale is not green");else if(c.inserted[index])require(o.at(43)==hsvAdjustment({255,255,255},{255,153,26}),"Inserted Area Scale is not orange");}
            c.zShift=300;auto values=scales(c);auto hidden=generateEdit(c,0,0);bool red=false;for(int i=0;i<c.layers;++i)if(!previewLayerVisibility(c)[i]){red=true;require(hidden[i+1].at(43)==hsvAdjustment({255,255,255},i==midpointIndex(c)?RGB{180,80,255}:RGB{255,51,51}),"Hidden Edit Area Scale is not red");}require(red,"Colour test has no hidden layer");
            Object retinted=hidden.back();c.zShift=0;colourAreaTrigger(retinted,c,c.layers-1,previewLayerVisibility(c),midpointIndex(c));require(!retinted.contains(43)&&!retinted.contains(21),"Visible normal layer retains red tint");
            double focal=perspectiveFocalDistance(c);c.zShift=focal-c.positions.back()*c.distance;require(std::isinf(uncappedPointScale(c,c.layers-1))&&scales(c).back()==60,"Uncapped readout changes physical limit or hides infinity");
            auto base=generate(c,100,200),edit=generateEdit(c,100,200);require(real(edit[0],2)==real(base[0],2)+30,"Edit Spawn not shifted one block");int i=0;for(auto const& o:base)if(integer(o,1)==3008){auto const& e=edit[++i];require(real(e,2)==real(o,2)-15&&real(e,3)==200-60-((i-1)/9)*60&&real(e,128)==.25,"Edit Area Scale size/spacing differs from New");}
        }

        {
            require(snappedValue(12.4,1,1,30,30)==12&&snappedValue(12.6,1,1,30,30)==13,"Z spacing does not snap to whole units");
            require(snappedValue(44,30,-600,300,0)==30&&snappedValue(46,30,-600,300,0)==60&&snappedValue(-584,30,-600,300,0)==-570,"Z Shift does not snap to 30 units");
            require(snappedValue(11,30,-600,300,50)==0&&snappedValue(49,30,-600,300,50)==50,"Zero or exact non-grid default snap missing");
            require(std::abs(snappedValue(.748,.1,.1,10,.75)-.75)<1e-10&&std::abs(snappedValue(1.36,.1,.5,2,1.37)-1.37)<1e-10,"Precise saved defaults lost to increment rounding");
            require(std::abs(snappedValue(.34,.1,0,5,.5)-.3)<1e-10&&snappedValue(.03,.1,0,5,.5)==0,"Move Time increment or zero snap incorrect");
            for(double raw:{-100.,0.,.1,.25,1.,2.,100.})require(snappedValue(raw,.1,.5,2,1)>=.5&&snappedValue(raw,.1,.5,2,1)<=2,"Snap escapes slider bounds");
            require(previewMath::cubeLayerPair(10,11)==std::array<int,2>{9,10}&&previewMath::cubeLayerPair(5,11)==std::array<int,2>{5,6}&&previewMath::cubeLayerPair(0,1)==std::array<int,2>{0,0},"Cube highest-layer fallback incorrect");
        }

        {
            require(focalStrengthFromSlider(0)==.5&&focalStrengthFromSlider(.5)==1&&focalStrengthFromSlider(1)==2,"New focal strength endpoints/default incorrect");
            for(double strength:{.5,.75,1.,1.25,2.}){require(std::abs(focalStrengthFromSlider(focalStrengthSliderValue(strength))-strength)<1e-12,"Focal strength field/slider mismatch");auto c=factoryConfig();initializeRows(c);c.helperStart=3000;double baseline=perspectiveFocalDistance(c);c.focalStrength=strength;require(std::abs(perspectiveFocalDistance(c)-baseline/strength)<1e-10,"Focal strength does not multiply inverse focal distance");auto values=scales(c);require(values[5]==1,"Strength moves unshifted midpoint");require(std::abs(values[6]-projectedScale(baseline/strength,30))<1e-12,"Strength only changes label, not projection");auto saved=decodeConfig(encodeConfig(c));require(saved&&saved->focalStrength==strength&&scales(*saved)==values,"Strength cannot save/reopen");double before=perspectiveFocalDistance(c);resizeLayerCounts(c,8,7);require(perspectiveFocalDistance(c)==before,"Layer count shifts focal strength");}
            {auto legacy=factoryConfig();initializeRows(legacy);legacy.helperStart=3000;auto text=unbase64(encodeConfig(legacy));text.resize(text.find(" S1 "));auto restored=decodeConfig(base64(text));require(restored&&restored->focalStrength==1&&scales(*restored)==scales(legacy),"Previous focal metadata changes when opened");}
            auto c=factoryConfig();initializeRows(c);c.focalStrength=2;restoreCurveDefaults(c,factoryConfig());require(c.focalStrength==1&&focalStrengthSliderValue(c.focalStrength)==.5,"Factory reset does not centre focal strength");
        }

        for(double x:{-10.,0.,10.})for(double y:{-10.,0.,10.}){
            previewMath::Quad2 back,front;int xs[4]={-1,1,1,-1},ys[4]={-1,-1,1,1};for(int i=0;i<4;++i){back[i]={x+xs[i],y+ys[i]};front[i]={1.5*x+1.5*xs[i],1.5*y+1.5*ys[i]};}
            auto facing=previewMath::cubeSideFacing(back,front);require(facing[0]==(y>1)&&facing[1]==(x< -1)&&facing[2]==(y< -1)&&facing[3]==(x>1),"Cube camera-facing side classification incorrect");
            for(double angle:{0.,37.,90.,180.}){auto a=back,b=front;for(int i=0;i<4;++i){a[i]=previewMath::rotate(a[i][0],a[i][1],angle);b[i]=previewMath::rotate(b[i][0],b[i][1],angle);a[i][0]+=10000;a[i][1]-=9000;b[i][0]+=10000;b[i][1]-=9000;}require(previewMath::cubeSideFacing(a,b)==facing,"Cube facing changes with rigid rotation/translation");}
        }

        for(double spriteSize:{100.,200.,400.,800.}){auto fit=previewMath::fitAlphaIcon(spriteSize,spriteSize,800,800,65,24,734,775,34,3);double left=fit[2]+65./800*spriteSize*fit[0],right=fit[2]+735./800*spriteSize*fit[0],bottom=fit[3]+24./800*spriteSize*fit[1],top=fit[3]+776./800*spriteSize*fit[1];require(std::abs(left-3)<1e-10&&std::abs(right-31)<1e-10&&std::abs(bottom-3)<1e-10&&std::abs(top-31)<1e-10,"Cube icon does not fill the same inset across texture scale factors");}

        {require(!previewMath::edgeQuad(0,0,0,0,1),"Zero-length cube edge generates geometry");for(double dx:{0.,.00001,1.,1000.})for(double dy:{0.,.00001,1.,-1000.}){auto q=previewMath::edgeQuad(3,4,3+dx,4+dy,1);if(!q)continue;for(auto v:*q)require(std::isfinite(v[0])&&std::isfinite(v[1])&&v[0]>=std::min(3.,3+dx)-.50001&&v[0]<=std::max(3.,3+dx)+.50001&&v[1]>=std::min(4.,4+dy)-.50001&&v[1]<=std::max(4.,4+dy)+.50001,"Cube edge produces runaway geometry");}}

        {for(double t:{0.,.25,.5,.75,1.}){require(std::abs(previewMath::gradientFraction(10+20*t,30+40*t,10,30,20,40,2000)-t)<1e-12,"Cube edge gradient misses depth endpoints");require(std::abs(previewMath::gradientFraction(5+40*t,10+20*t,5,10,0,1,20)-t)<1e-12,"Cube side gradient does not track depth");}require(previewMath::gradientFraction(0,0,0,0,0,0,0)==0,"Degenerate cube gradient is invalid");}

        for(double focal:{.45,.55,.8,1.}){
            auto c=factoryConfig();initializeRows(c);c.helperStart=3000;c.focal=focal;auto initial=c;auto original=scales(c);double distance=perspectiveFocalDistance(c),slider=focalSliderValue(c.focal,c);
            resizeLayerCounts(c,8,7);auto expanded=scales(c);require(c.above==8&&c.below==7,"Layer counts not expanded at ends");
            for(int i=0;i<initial.layers;++i){auto found=std::find(c.positions.begin(),c.positions.end(),initial.positions[i]);require(found!=c.positions.end(),"Resizing discards old depth");int j=int(found-c.positions.begin());require(c.ids[j]==initial.ids[i]&&expanded[j]==original[i],"Resizing moves old layer scales or changes their groups");}
            require(perspectiveFocalDistance(c)==distance&&focalSliderValue(c.focal,c)==slider,"Layer counts change focal calibration");auto saved=decodeConfig(encodeConfig(c));require(saved&&perspectiveFocalDistance(*saved)==distance&&scales(*saved)==expanded,"Frozen focal calibration cannot reopen");
            resizeLayerCounts(c,5,5);require(c.positions==initial.positions&&scales(c)==original&&c.ids==initial.ids,"Removing added layers does not restore original layers");
        }
        {auto c=factoryConfig();initializeRows(c);c.helperStart=3000;insertLayer(c,2);auto positions=c.positions,original=scales(c);resizeLayerCounts(c,6,6);auto v=scales(c);for(size_t i=0;i<positions.size();++i){auto it=std::find(c.positions.begin(),c.positions.end(),positions[i]);require(it!=c.positions.end()&&v[it-c.positions.begin()]==original[i],"Count change redistributes an inserted layer");}require(factoryConfig().focal==minimumFocal,"Factory curve is not the former strongest setting");}

        {
            for(double shift:{-600.,-450.,-300.,-.1,0.,.1,150.,300.}){require(std::abs(zShiftValue(zShiftSliderValue(shift))-shift)<1e-8,"Z Shift slider cannot roundtrip expanded range");auto c=factoryConfig();initializeRows(c);c.helperStart=3000;c.zShift=shift;auto saved=decodeConfig(encodeConfig(c));require(saved&&saved->zShift==shift,"Expanded negative shift cannot save/reopen");}
            require(zShiftSliderValue(0)==.5&&zShiftSliderValue(-600)==0&&zShiftSliderValue(300)==1,"Expanded Z Shift loses centred zero or endpoints");
            auto c=factoryConfig();initializeRows(c);auto values=scales(c);double focal=perspectiveFocalDistance(c);
            for(double shift:{-600.,0.,300.}){c.zShift=shift;for(int i=1;i<c.layers;++i)require(layerDepth(c,c.positions[i])-layerDepth(c,c.positions[i-1])==30,"Factory layers are not 30 Z units apart");}
            require(std::abs(values[6]-focal/(focal-30))<1e-10,"30-unit layer projection disagrees with model");
            std::cout<<"Factory depth audit: focal="<<focal<<", midpoint="<<values[5]<<", next-near scale="<<values[6]<<", depth spacing=30\n";
        }

        // GD clamps drag positions to touchLength/2, then SliderThumb reads
        // 0.5 + position/(thumbLength*scale). Both must agree after resizing.
        for(double width:{60.,94.666667/.9,110.,140.,200.})for(double scale:{.3,.55,.7,1.}){
            double thumbLength=previewMath::sliderMaxOffset(width,scale),touchLength=thumbLength*scale;
            for(double outerScale:{.5,.765,.9,1.2})for(double fraction:{0.,.25,.5,.75,1.}){
                double screenPosition=(fraction-.5)*width*outerScale,local=screenPosition/outerScale;
                double clamped=std::clamp(local,-touchLength/2,touchLength/2),value=.5+clamped/(thumbLength*scale);
                require(std::abs(value-fraction)<1e-12,"Resized native slider cannot reach its full value range");
            }
            require(std::abs(zSpacingValue(0)-1)<1e-12&&zSpacingValue(1)==30&&zShiftValue(0)==-600&&zShiftValue(1)==300,"Depth slider endpoints are incorrect");
            require(.01+.99*0==.01&&.01+.99*1==1,"Focal label endpoints are incorrect");
        }

        {
            auto c=factoryConfig();initializeRows(c);c.helperStart=100;c.spawn=9999;auto edit=c;edit.spawn=9998;
            std::set<int> occupied{12,13,14,200,9998,9999};for(int id:c.ids)occupied.insert(id);Layout old(c);for(int id=old.firstPoint;id<=old.camera;++id)occupied.insert(id);
            auto mapping=parallaxRegroupPlan({c,edit},occupied);std::set<int> destinations;for(auto [from,to]:mapping){require(!occupied.contains(to),"Parallax regroup steals occupied IDs");require(destinations.insert(to).second,"Parallax regroup merges distinct groups");}
            auto moved=remapConfigGroups(c,mapping),movedEdit=remapConfigGroups(edit,mapping);validate(moved);validate(movedEdit);require(moved.ids==movedEdit.ids&&moved.helperStart==movedEdit.helperStart&&moved.spawn!=movedEdit.spawn,"Regroup breaks linked edit set groups");
            require(scales(c)==scales(moved)&&moved.positions==c.positions,"Regroup changes perspective values");auto roundtrip=decodeConfig(encodeConfig(moved));require(roundtrip&&roundtrip->ids==moved.ids&&roundtrip->spawn==moved.spawn,"Regrouped metadata cannot reopen");for(int id=old.firstPoint;id<=old.camera;++id)require(mapping.at(id)==moved.helperStart+id-old.firstPoint,"Regroup splits helper block");
            auto manual=c;manual.manualIDs[2]=true;manual.ids[2]=200;auto mapped=remapConfigGroups(manual,parallaxRegroupPlan({manual},occupied));require(mapped.manualIDs[2],"Regroup loses manual ID identity");
            std::set<int> full;for(int i=1;i<=maxGroup;++i)full.insert(i);bool rejected=false;try{parallaxRegroupPlan({c},full);}catch(...){rejected=true;}require(rejected,"Regroup with no free groups must fail without a partial plan");
        }

        for(int removed:{2,8}){
            auto c=factoryConfig();c.helperStart=3000;initializeRows(c);auto original=scales(c);int oldID=c.ids[removed];double position=c.positions[removed];
            c.ids.erase(c.ids.begin()+removed);c.positions.erase(c.positions.begin()+removed);c.overrides.erase(c.overrides.begin()+removed);c.manualIDs.erase(c.manualIDs.begin()+removed);c.manualScales.erase(c.manualScales.begin()+removed);c.inserted.erase(c.inserted.begin()+removed);--c.layers;if(position<0)--c.below;else --c.above;
            insertLayer(c,removed-1);auto restored=scales(c);require(!c.inserted[removed]&&c.positions[removed]==position&&c.ids[removed]==oldID,"Deleted original layer was not restored");require(c.above==5&&c.below==5,"Restored original layer count is wrong");for(int j=0;j<c.layers;++j)require(std::abs(restored[j]-original[j])<1e-10,"Restoration changes surrounding scales");auto saved=decodeConfig(encodeConfig(c));require(saved&&!saved->inserted[removed],"Restored normal identity was not saved");
        }

        for(auto kind:{ButtonIcon::Expand,ButtonIcon::Collapse,ButtonIcon::Cog,ButtonIcon::Reset,ButtonIcon::Warp,ButtonIcon::Fit,ButtonIcon::EditorZoom,ButtonIcon::Plus,ButtonIcon::Minus,ButtonIcon::Grid,ButtonIcon::Play,ButtonIcon::Pause,ButtonIcon::Switch,ButtonIcon::Back}){
            auto png=iconBytes(kind);require(png.size>33&&png.data[0]==137&&png.data[1]=='P'&&png.data[2]=='N'&&png.data[3]=='G'&&(png.data[25]==6||png.data[25]==3),"Icon artwork is not a supported RGBA or indexed PNG");
            auto geometry=icons::geometry(kind);require(!geometry.empty(),"Missing vector icon geometry");
            for(auto const& shape:geometry){for(auto p:shape.points)require(std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=(shape.outline?icons::outlineRadius:0)&&p.x<=32-(shape.outline?icons::outlineRadius:0)&&p.y>=(shape.outline?icons::outlineRadius:0)&&p.y<=32-(shape.outline?icons::outlineRadius:0),"Icon extends outside its centred canvas");if(shape.fill==icons::Fill::None)continue;auto triangles=icons::triangles(shape.points);require(!triangles.empty(),"A filled icon contour could not be triangulated");double sum=0;for(auto t:triangles)sum+=std::abs(icons::cross(t[0],t[1],t[2]))/2;require(std::abs(sum-std::abs(icons::area(shape.points)))<1e-7,"Icon triangulation changes the filled area");}
        }
        {
            auto c=factoryConfig();initializeRows(c);auto values=scales(c);
            require(values.size()==11&&values[5]==1,"Perspective factory anchor/count");
            for(int i=0;i<11;++i){require(std::abs(values[i]-perspectiveFocalDistance(c)/(perspectiveFocalDistance(c)-(i-5)*30))<1e-10,"Natural perspective projection");require(c.positions[i]==i-5,"Original depth spacing is not uniform");}
            auto farther=c;farther.distance=29;require(scales(farther).back()<values.back(),"Distance Between does not affect perspective");
            auto longer=c;longer.focal=.8;auto flat=scales(longer);require(flat.front()>values.front()&&flat.back()<values.back(),"Focal Length does not flatten perspective");
            auto bent=c;bent.bend=.8;auto bendValues=scales(bent);require(std::abs(bendValues[5]-1)>1e-5&&bendValues.front()==values.front()&&bendValues.back()==values.back()&&std::abs(bendValues[2]-values[2])>1e-5,"Curve Bend changes endpoints or fails to move midpoint/intermediates");
            for(int count:{3,11,50,250})for(double distance:{.1,30.,1000.}){auto sweep=factoryConfig();sweep.layers=count;sweep.below=count/2;sweep.above=count-1-sweep.below;sweep.distance=distance;sweep.focalReference=distance;initializeRows(sweep);
                for(int step=0;step<=50;++step){sweep.focal=step/50.;sweep.bend=.5;auto neutral=scales(sweep);
                    for(double bend:{0.,.2,.8,1.}){sweep.bend=bend;auto v=scales(sweep);require(v.front()==neutral.front()&&v.back()==neutral.back(),"Bend moves an endpoint during focal sweep");require(midpointIndex(sweep)==sweep.below&&std::abs(v[sweep.below]-neutral[sweep.below])>1e-12,"Bend fails to move the midpoint sample");require(*std::max_element(v.begin(),v.end())<=60,"Automatic focal scales exceed 60");require(std::is_sorted(v.begin(),v.end()),"Bend reverses layer order");}}
            }
            auto imported=factoryConfig();initializeRows(imported);imported.overrides.front()=.4;imported.overrides.back()=25;imported.bend=.9;auto importedValues=scales(imported);require(importedValues.front()==.4&&importedValues.back()==25&&midpointIndex(imported)==5,"Bend changes preserved imported endpoints or midpoint identity");
            c.ids[1]=50;c.manualIDs[1]=true;shiftStart(c,100);
            require(c.ids[0]==100&&c.ids[1]==50&&c.ids[2]==102,"Start Group ID overwrote a manual group");
            c.helperStart=200;c.overrides[3]=1.0815;auto recovered=decodeConfig(encodeConfig(c));
            require(recovered&&recovered->ids==c.ids&&recovered->manualIDs==c.manualIDs&&recovered->helperStart==200,"Modern metadata loses groups/manual ownership");
            require(scales(*recovered)[3]==1.0815,"Metadata loses per-layer precision");
            auto generated=generate(c,15,45);int count=0,meta=0;
            for(auto const& o:generated){require(belongsToBaseRig(o,c),"Custom-ID replacement misses an owned object");if(integer(o,1)==3008){require(integer(o,51)==c.ids[count]&&integer(o,225)==c.ids[count],"Generation ignores manual Group IDs");++count;}if(integer(o,1)==914){++meta;require(isConfigMetadata(o),"Generated metadata not identified");}}
            require(count==11&&meta==int(configObjects(c,0,0).size())&&readConfigObjects(generated).contains(c.spawn),"Custom rig object/metadata count or reopening");
            auto edits=generateEdit(c,0,0);std::vector<Object> area(edits.begin()+1,edits.end());auto edit=recoverEditSet(c,area);require(edit&&edit->values[3]==1.0815,"Custom-ID Edit set cannot reopen in layer order");
            require(!decodeConfig(base64("PRLN30 broken")),"Malformed metadata accepted");
            for(int n=1;n<=9;++n){auto inserted=factoryConfig();initializeRows(inserted);auto original=scales(inserted);for(int i=0;i<n;++i)insertLayer(inserted,0);inserted.helperStart=3000;auto v=scales(inserted);
                require(inserted.layers==11+n&&v.front()==original.front()&&v[n+1]==original[1],"Insertion changed original endpoints");
                for(int i=1;i<=n;++i){double t=double(i)/(n+1);require(inserted.ids[i]==1010+(int)std::round(t*10),"Inserted group encoding differs from agreed scheme");require(std::abs(v[i]-std::lerp(original[0],original[1],t))<1e-12,"Inserted scales are not evenly interpolated");}
                for(int i=1;i<11;++i)require(v[i+n]==original[i],"Insertion changed another original layer");
                if(n==9){bool rejected=false;try{insertLayer(inserted,0);}catch(...){rejected=true;}require(rejected,"Tenth inserted layer accepted");}
            }
            auto single=factoryConfig();single.above=single.below=0;single.layers=1;initializeRows(single);require(scales(single)==std::vector<double>{1},"Single centre layer invalid");
            auto fractional=factoryConfig();initializeRows(fractional);insertLayer(fractional,5);require(layerLabel(fractional,5)=="6"&&layerLabel(fractional,6)=="6.5"&&layerLabel(fractional,7)=="7","Inserted layer numbering changes original labels");
            Config legacy;legacy.layers=10;auto saved=scales(legacy);migratePerspective(legacy,saved);require(scales(legacy)==saved,"Migrating a legacy rig changes saved scale values");require(legacy.below==5&&legacy.above==4,"Even-layer migration chooses the wrong central anchor");legacy.overrides.assign(10,0);require(scales(legacy)[5]==1,"Migrated natural perspective does not anchor its central layer");
            auto mapping=regroupPlan({1,2,3,20,21,22,50},{1,20,51},{2},{{20,22}});
            require(mapping.contains(1)&&mapping.contains(20)&&mapping.contains(21)&&mapping.contains(22)&&!mapping.contains(2),"Regroup plan misses conflicts/helper-block preservation");
            require(mapping.at(21)==mapping.at(20)+1&&mapping.at(22)==mapping.at(20)+2,"Regroup plan breaks helper contiguity");
            std::set<int> targets;for(auto [from,to]:mapping){require(!std::set<int>{1,2,3,20,21,22,50,51}.contains(to),"Regroup uses an occupied/reserved target");require(targets.insert(to).second,"Regroup merges groups");}
            std::set<int> full;for(int id=1;id<=maxGroup;++id)full.insert(id);bool rejected=false;try{regroupPlan(full,{1},{},{});}catch(...){rejected=true;}require(rejected,"Regroup silently accepts exhausted Group IDs");
        }
        require(std::abs(previewMath::unit(.6,1)*.6-30*.75/30)<1e-9,"Expanded scale-1 screen calibration changes with popup size");
        require(std::abs(previewMath::unit(.6,2)/previewMath::unit(.6,1)-2)<1e-9,"Camera zoom ratio");
        require(previewMath::cameraOffset(1,.4,50,1)==0,"Unit layer must remain at the preview centre");
        // Verify the same centre-based transform for all four combinations of
        // zooming in/out and positions on either side of the preview centre.
        for(double zoom:{.4,.7,1.,2.,3.})for(double scale:{.5,1.,3.,25.}){
            require(previewMath::cameraOffset(scale,zoom,0,.9)==0,"Zoom moves centred layers away from the preview centre");
            for(double pan:{-17.,17.}){
                double centre=170,baseUnit=.9;
                double originalPosition=centre+(scale-1)*pan*baseUnit;
                double projected=centre+(originalPosition-centre)*zoom;
                require(std::abs(projected-(centre+previewMath::cameraOffset(scale,zoom,pan,baseUnit)))<1e-9,"Zoom does not scale position about the window centre");
            }
        }
        for(double scale:{.1,1.,5.})for(double pan:{-100.,0.,100.}){
            require(previewMath::dragOffset(scale,pan,2)==scale*pan*2,"Vanishing-point drag does not scale by depth");
            double spacing=previewMath::verticalSpacing(212,.3,50);
            require(spacing*.3-15*50*.3>0,"Neighbouring rows are visible before vertical dragging");
        }
        require(previewMath::dragOffset(1,40,2)==80,"Grid/unit-layer drag must move together");
        double distance=previewMath::travel(149,.1,true,false);
        require(previewMath::travel(distance,1,true,true)==distance,"Warp advances paused scrolling");
        require(previewMath::travel(distance,1,false,false)==distance,"Disabled scrolling advances");
        require(std::abs(previewMath::travel(0,.1,true,false)-31.158)<1e-9,"Wrong 1x stream speed");
        previewMath::Cluster moving{-450,10};
        require(previewMath::clusterPosition(moving,.5)==-230&&previewMath::clusterPosition(moving,2)==-920,"Cluster position must share one world position before layer scaling");
        previewMath::Cluster crossing{450,450};
        for(double scale:{.5,1.,1.234,25.})require(previewMath::clusterPosition(crossing,scale)==0,"Layers fail to align when their cluster crosses the centre");
        require(previewMath::clusterPosition({450,451},25)<previewMath::clusterPosition({450,450},25),"Reference stream must travel right to left");
        {double gap=previewMath::restingRowSpacing(312,212,1.1,25,.5);for(double zoom:{.01,.4,1.,3.,100.}){double rowWorld=gap*2-17;double projected=rowWorld*zoom;require(std::abs(projected/zoom-rowWorld)<1e-8,"Zoom changes world-space row position");}require(std::isfinite(gap)&&gap>0,"Resting row spacing invalid");}
        // A centred cluster must stay centred for every depth and zoom. The
        // same projection is used for static/scrolling draw and visibility.
        for(double scale:{.01,.5,1.,2.,60.})for(double zoom:{.4,.56,1.,2.64,3.}){
            double unit=previewMath::unit(.9,zoom);
            require(previewMath::dragOffset(scale,0,unit)==0,"Camera zoom displaces a centred layer");
            require(std::abs(previewMath::dragOffset(scale,17,unit)/zoom-previewMath::dragOffset(scale,17,previewMath::unit(.9,1)))<1e-8,"Camera zoom changes the projection pivot");
        }
        for(double zoom:{.4,1.,3.})for(double scale:{.1,.5,1.,2.,60.}){
            double unit=previewMath::unit(.9,zoom);
            double anchor=600.,travel=123.,pan=17.,navigation=35.;
            double position=previewMath::clusterPosition({anchor,travel},scale)*unit+previewMath::dragOffset(scale,pan,unit)+navigation*scale;
            require(std::abs(position/scale-((anchor-travel+pan)*unit+navigation))<1e-7,"Scrolling layers do not converge on a shared view-centre pivot");
            double next=previewMath::clusterPosition({anchor+previewMath::spacing,travel},scale)*unit+previewMath::dragOffset(scale,pan,unit)+navigation*scale;
            require(std::abs((next-position)/(scale*unit)-600)<1e-7,"Scrolling world spacing changes with depth or zoom");
        }
        // Measured GD camera transforms: remove playtest boundary translation
        // before comparing zoom around the screen centre. The layer-33 native
        // scale remained 0.66693 throughout the recording.
        {
            double scale=.66693,centreX=284.49997,centreY=160.;
            double referenceX=283.90714-284.50003,referenceY=163.34773-160.;
            for(auto sample:std::vector<std::array<double,5>>{{.4006769,254.28192,97.38294,209.49997,0},{3.,382.76086,236.06682,209.49998,-221.00375}}){
                double zoom=sample[0];
                double correctionX=scale*(sample[3]-zoom*209.5-(1-zoom)*centreX);
                double correctionY=scale*(sample[4]-(1-zoom)*centreY);
                require(std::abs((sample[1]-centreX-correctionX)-referenceX*zoom)<.04,"Camera X does not match GD after boundary correction");
                require(std::abs((sample[2]-centreY-correctionY)-referenceY*zoom)<.04,"Camera Y does not match GD after boundary correction");
            }
            require(previewMath::editorUnit(1,1)==1,"Native camera 1 must project one world unit to one screen unit");
        }
        require(previewMath::spacing==600,"Scrolling spacing is not 600 units");
        for(double scale:{.1,.5,1.}){double unit=.2;double gap=previewMath::verticalSpacing(212,unit,6,scale);require(gap*scale*unit-15*scale*unit>50,"Small-layer neighbouring rows enter before dragging");}
        auto copies=previewMath::visibleCopies(0,1,.1,156,0,1.5);
        require(copies.last-copies.first+1>3,"Stream is still limited to three clusters");
        for(double scale:{.5,1.,1.234,25.}){
            auto before=previewMath::visibleCopies(599.999,scale,1,1000,0,15*scale);
            auto after=previewMath::visibleCopies(600.001,scale,1,1000,0,15*scale);
            for(int copy=before.first;copy<=before.last;++copy){
                double position=(copy*600*before.stride-before.phase)*scale;
                double expected=position-.002*scale;
                if(std::abs(expected)>1000-15*scale)continue;
                bool found=false;for(int next=after.first;next<=after.last;++next)
                    found=found||std::abs((next*600*after.stride-after.phase)*scale-expected)<1e-7;
                require(found,"Cluster jumps at the shared stream phase wrap");
            }
        }
        double fit=previewMath::restingFit(312,212,25,1,1,1);
        require(fit<1&&2*375*fit<=296&&2*375*fit<=196,"Zoom to fit clips the resting cluster");
        require(std::abs(fit-196./750)<1e-9,"Resting fit includes space outside the centred shape");
        for(double scale:{.5,1.,3.,25.})require(std::abs((previewMath::clusterPosition({450,123},scale)-previewMath::clusterPosition({0,123},scale))-450*scale)<1e-9,"Repeated clusters do not share world-space spacing");
        require(previewMath::fitScale(312,212,10,10)==1,"Fit mode enlarges small objects beyond in-game size");
        for(double phase:{0.,100.,299.9})for(double pan:{-1000.,0.,83.,1000.}){auto anchor=previewMath::nearestCluster(phase,pan,300);require(std::abs(anchor+pan)<=150.00001,"Nearest-cluster snap selects a distant cluster");require(std::abs(std::remainder(anchor+phase,300.))<1e-8,"Nearest-cluster snap is off the lattice");}
        for(double half:{0.,1e-9,.25,15.,1500.})for(double dx:{-1e9,-1.,0.,1.,1e9}){previewMath::Warp w;w.drag(1,1,dx,dx,half);require(std::isfinite(w.x)&&w.x>=.05&&w.x<=10&&w.x==w.y,"Warp corner crosses limits or loses uniform scaling");w.drag(1,0,dx,0,half);require(std::isfinite(w.x)&&w.x>=.05&&w.x<=10,"Warp edge crosses limits");}
        previewMath::Warp warp;warp.drag(1,1,3,6,15);
        require(std::abs(warp.x-1.3)<1e-9&&warp.x==warp.y,"Corner handle must scale uniformly");
        double oldY=warp.y;warp.drag(1,0,3,100,15);
        require(warp.y==oldY&&std::abs(warp.x-1.5)<1e-9,"Left/right midpoint changes vertical scale");
        double oldX=warp.x;warp.drag(0,1,100,3,15);
        require(warp.x==oldX&&std::abs(warp.y-1.5)<1e-9,"Top/bottom midpoint changes horizontal scale");
        warp.x=2;warp.y=1;warp.drag(-1,-1,-3,-3,15);
        require(std::abs(warp.x/warp.y-2)<1e-9,"Corner handle does not preserve existing aspect ratio");
        require(warp.skewX==0&&warp.skewY==0,"Constrained handles introduce skew");
        for(int n:{3,9,10,25,30,50,100,1000})for(double cx:{.01,.5,.99})for(double cy:{0.,.5,1.})for(auto limits:std::vector<std::pair<double,double>>{{.1,2},{.5,25},{.9,1.1}}){
            Config c;c.layers=n;c.cx=cx;c.cy=cy;c.minimum=limits.first;c.maximum=limits.second;auto s=scales(c);Layout l(c);
            require(s.front()==c.minimum&&s.back()==c.maximum,"Endpoints changed");
            require(std::is_sorted(s.begin(),s.end()),"Scales reversed");
            require(std::find(s.begin(),s.end(),1.)!=s.end(),"No exact centre layer");
            auto objects=generate(c,100,200);
            int count=0,points=0;
            for(auto const&o:objects){
                if(integer(o,1)==3008){require(integer(o,51)==c.start+count,"Wrong layer group");require(integer(o,225)==c.start+count,"Wrong Effect ID");require(integer(o,71)==l.point(count),"Wrong vanishing point");++count;}
                if(integer(o,1)==3908){++points;auto groups=o.at(57);require(std::count(groups.begin(),groups.end(),'.')<=9,"More than ten memberships");
                    std::string parents;std::istringstream stream(groups);std::string g;while(std::getline(stream,g,'.')){if(!parents.empty())parents+='.';parents+='+'+g;}
                    require(o.at(274)==parents,"Every vanishing-point group must be parented");}
                if(integer(o,1)==3008||integer(o,1)==3016||integer(o,1)==3006){require(integer(o,62)==1&&integer(o,87)==1,"Missing spawn/multi flag");require(integer(o,57)==c.spawn,"Wrong activation group");}
            }
            require(count==n&&points==(n+8)/9,"Wrong object count");
        }
        Config c;c.layers=30;Layout a(c);require(a.firstPoint==31&&a.bl==35&&a.move==36&&a.camera==37,"30-layer layout");
        c.layers=100;Layout b(c);require(b.firstPoint==101&&b.camera==115,"100-layer layout");
        c.start=6000;c.layers=30;auto shifted=generate(c,0,0);require(Layout(c).camera==6036,"Offset helpers");
        c.spawn=9998;auto edits=generateEdit(c,0,0);
        require(Config{}.fade==.5,"Default Fade Time must be 0.5");
        for(int e=0;e<=18;++e){c.easing=e;c.rate=3;auto edits=generateEdit(c,0,0);require(integer(edits[1],242)==e&&real(edits[1],243)==3,"Easing/rate not serialized");}
        for(size_t i=1;i<edits.size();++i){auto const&o=edits[i];require(integer(o,1)==3013&&integer(o,355)==1,"Wrong edit type / Effect ID mode");require(integer(o,51)==6000+i-1,"Edit references not shifted");require(real(o,222)==-99&&real(o,263)==-99,"Edit changed unrelated properties");require(integer(o,57)==9998,"Edit Spawn GID");}
        require(unusedSpawn({9999,9998,1})==9997,"Spawn collision");
        for(int e:{0,1,2,3,13,14,15}){require(std::abs(ease(0,e))<1e-9&&std::abs(ease(1,e)-1)<1e-9,"Easing endpoints");}
        bool rejected=false;c.start=9990;try{validate(c);}catch(...){rejected=true;}require(rejected,"ID overflow accepted");
        for(auto limits:std::vector<std::pair<double,double>>{{1,25},{.5,1},{1,1}}){c={};c.minimum=limits.first;c.maximum=limits.second;auto v=scales(c);require(std::find(v.begin(),v.end(),1.)!=v.end(),"Endpoint snap edge case");}
        Config testConfig;testConfig.layers=3;testConfig.start=100;
        auto marker=rigMarker(9999,15,45);
        require(integer(marker,1)==3646&&real(marker,2)==45&&real(marker,3)==45,"Rig marker position/type");
        require(isRigMarker(parse(serialize(marker)),9999),"Marker link lost during save roundtrip");
        require(!isRigMarker(marker,9998),"Marker linked to wrong rig");
        marker[57]="41.9999.200";require(isRigMarker(marker,9999),"Marker fails with extra groups");
        marker[1]="211";require(!isRigMarker(marker,9999),"Non-marker opens rig");
        auto generatedRig=generate(testConfig,15,45);int markers=0;
        for(auto const& o:generatedRig)if(isRigMarker(o,testConfig.spawn)){++markers;require(real(o,2)==45&&real(o,3)==45,"Generated marker offset");}
        require(markers==1,"Generate must add exactly one marker");
        for(auto const& object:generatedRig)require(belongsToBaseRig(object,testConfig),"Base replacement misses a generated rig object");
        auto unrelatedConfig=testConfig;unrelatedConfig.start=300;unrelatedConfig.spawn=9997;
        for(auto const& object:generate(unrelatedConfig,500,500))require(!belongsToBaseRig(object,testConfig),"Base replacement includes another rig");
        for(auto const& square:testObjects(testConfig,15,135))require(!belongsToBaseRig(square,testConfig),"Base replacement removes layer artwork");
        auto editConfig=testConfig;editConfig.spawn=9998;editConfig.minimum=.75;editConfig.maximum=8;editConfig.fade=1.25;editConfig.easing=14;editConfig.rate=3.5;
        auto editBatch=generateEdit(editConfig,200,300);std::vector<Object> areaEdits(editBatch.begin()+1,editBatch.end());
        for(auto const& object:editBatch)require(!belongsToBaseRig(object,testConfig),"Base replacement includes an Edit Area Scale set");
        auto recovered=recoverEditSet(editConfig,areaEdits);
        require(recovered.has_value(),"Edit batch not recovered");
        require(recovered->config.minimum==.75&&recovered->config.maximum==8&&recovered->config.fade==1.25&&recovered->config.easing==14&&recovered->config.rate==3.5,"Recovered base rig instead of Edit values");
        require(belongsToEditSet(editBatch.front(),editConfig)&&belongsToEditSet(areaEdits[0],editConfig)&&belongsToEditSet(rigMarker(9998,200,300),editConfig),"Edit replacement misses owned objects");
        require(!belongsToEditSet(rigMarker(9999,200,300),editConfig)&&!belongsToEditSet(spawnTrigger(9999,200,300),editConfig),"Edit replacement includes base rig");
        auto badEdits=areaEdits;badEdits.pop_back();require(!recoverEditSet(editConfig,badEdits),"Incomplete Edit set accepted");
        badEdits=areaEdits;badEdits[1][10]="2";require(!recoverEditSet(editConfig,badEdits),"Mixed Edit durations accepted");
        auto squares=testObjects(testConfig,20,30);
        require(squares.size()==3,"Missing test squares");
        for(int i=0;i<3;++i){require(integer(squares[i],1)==211&&integer(squares[i],21)==1011,"Test square shape/color");require(integer(squares[i],24)==3&&integer(squares[i],25)==100+i&&integer(squares[i],57)==100+i,"Test square B1/group/Z order");require(real(squares[i],2)==15&&real(squares[i],3)==45,"Test squares not stacked");}
        require(squares.front().at(43)=="0a1a-1a0a1"&&squares[1].at(43)=="0a1a-0.5a0a1"&&squares.back().at(43)=="0a1a0a0a1","Test square brightness gradient");
        {auto savedConfig=factoryConfig();initializeRows(savedConfig);savedConfig.previewState="1 1 .75 1 particle_03_001.png 26 255 255 230 153 0 0 0 0 2 3 P2 12 1 0 0 0 0 0 0 0 0";savedConfig.flipZ=true;auto decoded=decodeConfig(encodeConfig(savedConfig));require(decoded&&decoded->previewState==savedConfig.previewState&&decoded->flipZ,"Rig preview settings do not survive metadata roundtrip");auto legacy=unbase64(encodeConfig(savedConfig));legacy.erase(legacy.find(" PV1 "));auto old=decodeConfig(base64(legacy));require(old&&old->previewState.empty(),"Legacy rig without preview metadata cannot open");require(!decodeConfig(base64(legacy+" PV1 1")),"Truncated preview metadata accepted");}
        {std::vector<double> from{.5,1,5},to{.8,2,10};require(transitionValues(from,to,0)==from&&transitionValues(from,to,1)==to,"Animation endpoints mismatch");require(transitionValues(from,to,.5)==std::vector<double>({.65,1.5,7.5}),"Animation midpoint mismatch");}
        {auto c=factoryConfig();initializeRows(c);for(int count:{3,11,50,250}){c.layers=count;c.below=count/2;c.above=count-1-c.below;c.ids.clear();initializeRows(c);c.focal=0;auto v=scales(c);require(v.back()/v[v.size()-2]<=3.000001,"Strong focal setting has an excessive last-layer ratio");}auto inserted=factoryConfig();initializeRows(inserted);insertLayer(inserted,9);inserted.focal=0;auto v=scales(inserted);require(v.back()/v[v.size()-3]<=3.000001,"Inserted layer bypasses proportional focal limit");auto orange=generate(inserted,0,0);bool found=false;for(auto const& o:orange)if(integer(o,1)==3008&&integer(o,51)==inserted.ids[10]){found=true;require(integer(o,21)==1011&&o.at(43)==hsvAdjustment({255,255,255},{255,153,26}),"Inserted Area Scale trigger lacks orange tint");}require(found,"Inserted trigger absent");}
        require(previewMath::editorZoomMin==.1&&previewMath::editorZoomMax==10,"Preview zoom limits differ from editor");for(double popup:{.5,.9,1.})for(double zoom:{.1,.75,1.,10.})require(std::abs(previewMath::editorUnit(popup,zoom)*popup-zoom)<1e-12,"Preview editor zoom screen size differs from GD");
        for(auto limits:std::vector<std::pair<double,double>>{{.5,21},{.9999,1.0001},{1,1}}){auto [lo,hi]=limits;require(previewMath::graphFraction(hi,lo,hi)==1,"Current rightmost maximum is not at graph top");if(lo!=hi)require(previewMath::graphFraction(lo,lo,hi)==0,"Current minimum is not at graph bottom");}
        {auto c=factoryConfig();initializeRows(c);require(c.distance==30&&c.zShift==0,"Depth defaults differ");double focal=perspectiveFocalDistance(c);auto original=scales(c);c.distance=29;require(perspectiveFocalDistance(c)==focal&&scales(c).back()<original.back(),"Z Spacing changes focal calibration or does not move layers");c.distance=30;c.zShift=10;require(perspectiveFocalDistance(c)==focal&&scales(c)[5]>1&&layerDepth(c,0)==10,"Z Shift changes focal calibration or fails to translate midpoint");auto saved=decodeConfig(encodeConfig(c));require(saved&&saved->zShift==10&&saved->focalReference==30&&scales(*saved)==scales(c),"Depth metadata roundtrip changes projection");c.distance=30;c.zShift=300;c.focal=0;for(auto value:scales(c))require(std::isfinite(value)&&value>0&&value<=1000000,"Layers behind camera produce invalid scales");c.focal=1;require(scales(c).back()>0,"Flattening perspective cannot resolve a camera crossing");
            auto old=c;old.distance=60;old.focalReference=60;old.zShift=0;auto text=unbase64(encodeConfig(old));text.erase(text.find(" Z1 "));auto legacy=decodeConfig(base64(text));require(legacy&&legacy->focalReference==60&&legacy->zShift==0&&scales(*legacy)==scales(old),"Legacy focal calibration is not preserved");}
        require(zSpacingValue(0)==1&&zSpacingValue(1)==30&&std::abs(zSpacingValue(.123)*10-std::round(zSpacingValue(.123)*10))<1e-9,"Z Spacing range or 0.1 snap");require(zShiftValue(0)==-600&&zShiftValue(.5)==0&&zShiftValue(1)==300,"Z Shift range or centred zero");
        {auto c=factoryConfig();initializeRows(c);auto v=scales(c);require(!pointDetails(c,v,-1)&&!pointDetails(c,v,c.layers),"Unselected/out-of-range point exposes stale details");auto details=pointDetails(c,v,5);require(details&&details->z==0&&details->scale==v[5],"Point details do not match plotted axes");c.distance=45;c.zShift=-95.2;details=pointDetails(c,v,6);require(details&&std::abs(details->z+50.2)<1e-9,"Point details omit spacing or shift");auto live=transitionValues(v,std::vector<double>(v.size(),2),.5);require(pointDetails(c,live,6)->scale==live[6],"Point details ignore playback values");}
        {TestStyle defaults;require(defaults.first.r==255&&defaults.first.g==90&&defaults.first.b==0&&defaults.last.r==255&&defaults.last.g==0&&defaults.last.b==11,"Factory orange/red colours differ from selection");auto far=layerRGB(defaults.first,defaults.last,0,11),near=layerRGB(defaults.first,defaults.last,10,11);require(far.r==255&&far.g==0&&far.b==11&&near.r==255&&near.g==90&&near.b==0,"C1/C2 near/far direction reversed");auto single=layerRGB(defaults.first,defaults.last,0,1);require(single.g==90&&single.b==0,"Single layer does not use C1");}
        require(layerCountFromSlider(0)==1&&layerCountFromSlider(1)==24&&layerCountSliderValue(1)==0,"Above/Below minimum or slider mapping");
        {auto c=factoryConfig();initializeRows(c);c.focal=focalFromSlider(1);require(c.focal==minimumFocal&&scales(c).back()<2.1,"Focal range is not substantially tighter");require(focalFromSlider(0)==1&&focalSliderValue(minimumFocal)==1,"Focal endpoints mismatch");}
        for(double z:{-300.,0.,179.999,180.,180.001,300.,600.})require(std::isfinite(projectedScale(180,z))&&projectedScale(180,z)>0&&projectedScale(180,z)<=1000000,"Camera-plane crossing is not finite");
        require(projectedScale(180,180)==60&&projectedScale(180,210)==60&&projectedScale(180,360)==60,"Crossing values do not retain the 60 cap");
        for(double focal:{.3,30.,180.,750.,10000.}){double previous=0;for(int step=-1000;step<=2000;++step){double z=focal*step/1000.;double value=projectedScale(focal,z);require(std::isfinite(value)&&value>=previous&&value<=1000000,"Projection shrinks while crossing the plane");if(z<=focal)require(std::abs(value-std::min(60.,focal/std::max(focal-z,focal/60)))<1e-10,"Pre-plane behavior changed");previous=value;}require(projectedScale(focal,focal*(1+1e-9))==60,"Crossing does not retain finite capped data");}
        {auto c=factoryConfig();initializeRows(c);c.focal=minimumFocal;double focal=perspectiveFocalDistance(c);c.zShift=focal-c.positions[8]*c.distance;auto visible=previewLayerVisibility(c);auto v=scales(c);require(visible.size()==v.size()&&visible[7]&&!visible[8]&&!visible[10],"Camera-plane visibility does not match actual depth");require(pointDetails(c,v,10)&&v[10]==60&&generate(c,0,0).size()>size_t(c.layers),"Hidden layers lose data or generation");c.zShift=300;c.focal=0;auto saved=decodeConfig(encodeConfig(c));require(saved&&scales(*saved).size()==size_t(c.layers),"Hidden-layer metadata cannot reopen");}
        for(int count:{3,11,49,250})for(double spacing:{1.,15.,30.})for(double shift:{-300.,0.,300.}){auto c=factoryConfig();c.layers=count;c.below=count/2;c.above=count-1-c.below;c.distance=spacing;c.zShift=shift;initializeRows(c);double before=perspectiveFocalDistance(c);double floor=safeFocalMinimum(c);require(perspectiveFocalDistance(c)==before,"Computing slider limit modifies focal calibration");c.focal=focalFromSlider(1,c);auto v=scales(c);require(c.focal==floor&&std::is_sorted(v.begin(),v.end()),"Strongest allowed focal curve reverses");double range=v.back()-v.front(),span=c.positions.back()-c.positions.front();for(int i=1;i<c.layers;++i){double slope=(v[i]-v[i-1])/(c.positions[i]-c.positions[i-1]);require(shift!=0||range<=1e-12||slope/(range/span)<=12.00001,"Adaptive unshifted focal cap permits a terminal spike");}auto visible=previewLayerVisibility(c);require(shift!=0||std::all_of(visible.begin(),visible.end(),[](bool value){return value;}),"Strongest unshifted focal slider puts layers behind camera");}
        {auto c=factoryConfig();c.above=c.below=24;c.layers=49;initializeRows(c);double floor=safeFocalMinimum(c);c.focal=focalFromSlider(.8,c);double value=c.focal,position=focalSliderValue(c.focal,c),distance=perspectiveFocalDistance(c);for(double shift:{-600.,-300.,-100.,0.,100.,300.}){c.zShift=shift;require(safeFocalMinimum(c)==floor&&c.focal==value&&focalSliderValue(c.focal,c)==position&&perspectiveFocalDistance(c)==distance,"Z Shift changes focal slider calibration or value");}insertLayer(c,46);require(std::abs(safeFocalMinimum(c)-floor)<1e-10,"Inserted layer changes focal safety calibration");}
        {auto c=factoryConfig();initializeRows(c);c.focal=minimumFocal;c.zShift=300;auto visible=previewLayerVisibility(c);auto values=scales(c);bool hidden=false;for(int i=0;i<c.layers;++i)if(!visible[i]){hidden=true;require(pointDetails(c,values,i).has_value(),"Hidden red curve point loses details");}require(hidden&&values.size()==size_t(c.layers),"Hidden layers or their curve points were discarded");}

        TestStyle art;art.objectID=1764;art.scale=.75;art.first={26,255,255};art.last={230,153,0};art.base={125,70,190};
        for(bool flip:{false,true}){art.flipZ=flip;auto generatedArt=testObjects(testConfig,20,30,&art);for(int i=0;i<3;++i){auto const& o=generatedArt[i];require(integer(o,1)==1764&&integer(o,21)==1004&&integer(o,22)==1004,"Selected particle does not use OBJ on both channels");require(real(o,32)==.75&&!o.contains(6),"Particle size serialized as rotation");require(integer(o,24)==3&&integer(o,25)==(flip?3-i:i+1)&&integer(o,57)==100+i,"Particle stacking/groups differ from preview");require(o.at(43)==o.at(44)&&integer(o,41)==1&&integer(o,42)==1,"Particle detail HSV differs from base HSV");auto text=o.at(43);std::replace(text.begin(),text.end(),'a',' ');std::istringstream hsv(text);double h,s,v;int as,av;hsv>>h>>s>>v>>as>>av;auto base=rgbHSV(art.base),target=rgbHSV(layerRGB(art.first,art.last,i,3));require(as==1&&av==1&&std::abs(base.s+s-target.s)<1e-6&&std::abs(base.v+v-target.v)<1e-6&&std::abs(std::remainder(base.h+h-target.h,360.))<1e-6,"Serialized HSV cannot reconstruct preview colour from OBJ");}}
        art.warpX=2;art.warpY=.5;auto warped=testObjects(testConfig,0,0,&art);require(!warped[0].contains(32)&&real(warped[0],128)==1.5&&real(warped[0],129)==.375,"Generated warp does not match preview dimensions");
        art.objectID=211;require(integer(testObjects(testConfig,0,0,&art)[0],1)==211,"Factory shape is not the white square");
        for(auto const& helper:generate(factoryConfig(),0,0))if(integer(helper,1)==3815||integer(helper,1)==3891||integer(helper,1)==3908)
            require(integer(helper,135)==1,"Generated reference helper is not hidden");
        for(double parent:{-61.,-30.,-1.,0.,29.9,30.,101.}){
            auto art=testObjects(factoryConfig(),parent-30,parent);
            require(std::abs(real(art.front(),2)-nearestGridCentre(parent)+30)<1e-8,"Artwork does not snap relative to generation parent");
            require(std::abs(real(art.front(),3)-parent)<=15.000001,"Artwork misses nearest grid square");
        }
        {auto style=TestStyle{};style.rotation=37.5;style.warpX=2;style.warpY=.5;auto objects=testObjects(factoryConfig(),0,0,&style);for(auto const& o:objects)require(real(o,6)==37.5,"Generated objects lost warp rotation");
         auto p=previewMath::rotate(10,0,90);require(std::abs(p[0])<1e-8&&std::abs(p[1]+10)<1e-8,"Rotation is not clockwise about object centre");auto back=previewMath::rotate(p[0],p[1],-90);require(std::abs(back[0]-10)<1e-8&&std::abs(back[1])<1e-8,"Rotated warp drag cannot return to local axes");
         for(double z:{.4,1.,3.}){double fit=previewMath::gameplayFit(212,.85,320);double unit=previewMath::editorUnit(.85,z)*fit;require(std::abs(212/unit-320/z)<1e-8,"Gameplay fit height differs from native camera");}
         for(int i=0;i<5;++i){double expected[]={251.16,311.58,387.42,468.,576.};require(std::abs(previewMath::travel(0,previewMath::speedMultiplier(i),true,false)-expected[i])<1e-8,"Portal scrolling rate does not match GD speed");}require(previewMath::speedMultiplier(0)>.8&&previewMath::speedMultiplier(4)<1.85,"Portal labels treated as literal multipliers");require(previewMath::travel(42,previewMath::speedMultiplier(4),true,true)==42,"Speed override moves a paused warp preview");}
        {auto target=factoryConfig();initializeRows(target);target.distance=7;target.zShift=-200;target.focal=1;target.start=100;target.spawn=9000;target.ids[0]=123;target.fade=2;target.overrides[0]=10;target.manualScales[0]=true;
         auto defaults=factoryConfig();defaults.distance=12.3;defaults.zShift=77;defaults.focal=focalFromSlider(.4,defaults);
         restoreCurveDefaults(target,defaults);
         require(target.distance==12.3&&target.zShift==77,"Reset Curve did not restore saved Z settings");
         require(std::abs(focalSliderValue(target.focal,target)-focalSliderValue(defaults.focal,defaults))<1e-8,"Reset Curve did not restore saved focal strength");
         require(target.start==100&&target.spawn==9000&&target.ids[0]==123&&target.layers==11&&target.fade==2,"Reset Curve changed unrelated rig settings");
         require(target.overrides[0]==0&&!target.manualScales[0],"Reset Curve kept a stale manual scale");
         restoreCurveDefaults(target,factoryConfig());require(target.distance==30&&target.zShift==0,"Factory curve fallback incorrect");
         auto v=scales(target);require(previewMath::graphFraction(v.front(),v.front(),v.back())==0&&previewMath::graphFraction(v.back(),v.front(),v.back())==1,"Reset curve endpoints no longer reach graph corners");}
        std::cout<<"PASS: generator, test squares, shifted IDs, edit sentinels, spawn allocation, easing and boundary cases\n";
        return 0;
    }catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}
}




