#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>
#include <cstdint>

namespace parralen::previewMath {
// Native SliderThumb values divide position by (length * thumb scale).
inline double sliderMaxOffset(double trackWidth,double thumbScale){return trackWidth/std::max(.000001,std::abs(thumbScale));}

inline std::array<int,2> cubeLayerPair(int selected,int count){if(count<=0)return {-1,-1};selected=std::clamp(selected,0,count-1);if(count==1)return {0,0};int back=std::min(selected,count-2);return {back,back+1};}
using Quad2=std::array<std::array<double,2>,4>;
inline double quadArea(Quad2 const& q){double area=0;for(int i=1;i<3;++i)area+=(q[i][0]-q[0][0])*(q[i+1][1]-q[0][1])-(q[i][1]-q[0][1])*(q[i+1][0]-q[0][0]);return area/2;}
inline std::array<bool,4> cubeSideFacing(Quad2 const& back,Quad2 const& front){std::array<bool,4> facing{};double orientation=quadArea(front)>=0?1:-1;for(int i=0;i<4;++i){int j=(i+1)%4;Quad2 side{back[i],back[j],front[j],front[i]};facing[i]=quadArea(side)*orientation>1e-8;}return facing;}
inline std::array<double,4> fitAlphaIcon(double spriteWidth,double spriteHeight,double pixelWidth,double pixelHeight,double minX,double minY,double maxX,double maxY,double cell,double inset){double sx=(cell-2*inset)/(spriteWidth*(maxX-minX+1)/pixelWidth),sy=(cell-2*inset)/(spriteHeight*(maxY-minY+1)/pixelHeight);return {sx,sy,inset-minX/pixelWidth*spriteWidth*sx,inset-(pixelHeight-1-maxY)/pixelHeight*spriteHeight*sy};}
inline std::optional<std::array<std::array<double,2>,4>> edgeQuad(double ax,double ay,double bx,double by,double width){double dx=bx-ax,dy=by-ay,length=std::hypot(dx,dy);if(!std::isfinite(length)||length<1e-7||!std::isfinite(width)||width<=0)return {};double nx=-dy/length*width/2,ny=dx/length*width/2;return std::array<std::array<double,2>,4>{{{ax+nx,ay+ny},{ax-nx,ay-ny},{bx-nx,by-ny},{bx+nx,by+ny}}};}
inline double gradientFraction(double x,double y,double originX,double originY,double axisX,double axisY,double span){if(std::abs(span)<1e-10)return 0;return std::clamp(((x-originX)*axisX+(y-originY)*axisY)/span,0.,1.);}
inline double previewHeightScale(double height,double expandedHeight){return height/std::max(.000001,expandedHeight);}
inline constexpr float expandedButtonX(int slot){return 150.f+38.f*slot;}
inline double graphFraction(double value,double minimum,double maximum){return maximum==minimum?1.:(value-minimum)/(maximum-minimum);}
inline bool darkGrid(int r,int g,int b){return .2126*r+.7152*g+.0722*b>=127.5;}
inline constexpr double editorZoomMin=.1,editorZoomMax=10.;
inline double editorUnit(double popupScale,double zoom){return zoom/popupScale;}
inline constexpr double spacing=600., speed=311.58, editorZoom=.75;
inline double travel(double previous,double dt,bool scrolling,bool warp){
    return scrolling&&!warp?previous+std::max(0.,dt)*speed:previous;
}
struct Cluster {double anchor=0,distance=0;};
inline double clusterWorldPosition(Cluster const& cluster){return cluster.anchor-cluster.distance;}
inline double clusterPosition(Cluster const& cluster,double scale){return clusterWorldPosition(cluster)*scale;}
struct CopyRange {int first=1,last=0;double stride=1,phase=0;};
inline int boundedIndex(double value){return std::isfinite(value)?int(std::clamp(value,double(std::numeric_limits<int>::min()+1),double(std::numeric_limits<int>::max()-1))):0;}
inline constexpr size_t maxPreviewItems=4096;
// Preserve ordinary grids exactly. Sample dense grids evenly across both axes,
// with a bounded number of cells and no overflowing loop counters.
inline std::vector<std::array<int,2>> boundedCells(int first,int last,int firstRow,int lastRow,size_t budget){
    std::vector<std::array<int,2>> result;if(!budget||last<first||lastRow<firstRow)return result;
    uint64_t width=int64_t(last)-first+1,height=int64_t(lastRow)-firstRow+1;
    uint64_t columns=width,rows=height;
    if(width>budget/height){columns=std::min<uint64_t>(width,std::max<uint64_t>(1,uint64_t(std::sqrt(double(budget)*width/height))));rows=std::min<uint64_t>(height,std::max<uint64_t>(1,budget/columns));columns=std::min<uint64_t>(width,budget/rows);}
    result.reserve(size_t(columns*rows));
    auto sample=[](int start,uint64_t length,uint64_t index,uint64_t count){return int(int64_t(start)+(count==1?(length-1)/2:(length-1)*index/(count-1)));};
    for(uint64_t row=0;row<rows;++row)for(uint64_t column=0;column<columns;++column)result.push_back({sample(first,width,column,columns),sample(firstRow,height,row,rows)});
    return result;
}
inline CopyRange visibleCopies(double distance,double scale,double unit,double halfViewport,double pan,double halfExtent){
    double step=spacing*scale*unit;
    if(!std::isfinite(step)||step<=1e-12)return {};
    // Subpixel repetitions cannot be resolved individually. Thin only that
    // density to one sample per pixel; ordinary clusters have no count limit.
    double stride=std::max(1.,std::ceil(1/step));
    double phase=std::fmod(distance,spacing),projectedStep=step*stride;
    double shift=pan-phase*scale*unit;
    return {boundedIndex(std::ceil((-halfViewport-halfExtent-shift)/projectedStep)),
        boundedIndex(std::floor((halfViewport+halfExtent-shift)/projectedStep)),stride,phase};
}
inline double fitScale(double width,double height,double halfWidth,double halfHeight){
    return std::min({1.,std::max(1.,width-16)/(2*std::max(.001,halfWidth)),std::max(1.,height-16)/(2*std::max(.001,halfHeight))});
}
inline double restingFit(double width,double height,double maxScale,double cameraUnit,double extentX,double extentY){
    return fitScale(width,height,15*maxScale*cameraUnit*extentX,15*maxScale*cameraUnit*extentY);
}
// The popup's scale is cancelled so one unit has the same screen size as
// one editor unit at the editor's default 0.75 zoom.
inline double unit(double popupScale,double zoom){return editorZoom*zoom/popupScale;}
// Positions are offsets from the preview centre. Zoom scales those offsets
// and object dimensions by the same factor, without moving the pivot.
inline double cameraOffset(double scale,double zoom,double panWorld,double baseUnit){
    return (scale-1)*panWorld*baseUnit*zoom;
}
// Drag translates the vanishing point; depth scales offsets from that point.
inline double dragOffset(double scale,double panWorld,double renderedUnit){return scale*panWorld*renderedUnit;}
inline double verticalSpacing(double viewportHeight,double renderedUnit,double largestScale,double smallestScale=1){
    return .5*std::max(spacing,viewportHeight/std::max(.000001,renderedUnit*smallestScale)+30*largestScale);
}
inline double restingRowSpacing(double width,double height,double baseUnit,double maxScale,double minScale){
    return verticalSpacing(height,baseUnit*restingFit(width,height,maxScale,baseUnit,1,1),maxScale,minScale);
}
inline double nearestCluster(double phase,double pan,double gap){return std::round((phase-pan)/gap)*gap-phase;}
// Portal labels are names, not literal multiples of normal speed.
inline char const* speedLabel(int index){constexpr char const* labels[]={".5x","1x","2x","3x","4x"};return labels[std::clamp(index,0,4)];}
inline double scrollSpeed(int index){constexpr double unitsPerSecond[]={251.16,311.58,387.42,468.,576.};return unitsPerSecond[std::clamp(index,0,4)];}
inline double speedMultiplier(int index){return scrollSpeed(index)/speed;}
inline double gameplayFit(double previewHeight,double popupScale,double gameplayHeight){return previewHeight*popupScale/std::max(1.,gameplayHeight);}
inline std::array<double,2> rotate(double x,double y,double clockwise){double a=clockwise*3.141592653589793/180,c=std::cos(a),s=std::sin(a);return {x*c+y*s,y*c-x*s};}
struct Warp {
    double x=1,y=1,skewX=0,skewY=0,rotation=0;
    void drag(int column,int row,double dx,double dy,double half){
        if(!std::isfinite(dx)||!std::isfinite(dy)||!std::isfinite(half)||half<.000001)return;
        if(column&&row){
            // Project corner movement onto its diagonal, applying one common
            // multiplier so any existing aspect ratio is preserved.
            double factor=1+(column*dx*x+row*dy*y)/(half*(x*x+y*y));
            factor=std::clamp(factor,std::max(.05/x,.05/y),std::min(10/x,10/y));
            x*=factor;y*=factor;
        }else if(column)x=std::clamp(x+column*dx/half,.05,10.);
        else if(row)y=std::clamp(y+row*dy/half,.05,10.);
    }
};
}
