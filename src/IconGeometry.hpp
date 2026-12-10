#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace parralen {
enum class ButtonIcon { None, Expand, Cog, Reset, Warp, Fit, EditorZoom, Plus, Minus, Grid, Play, Pause, Switch, Back, AddAbove, AddBelow, Collapse, DoubleArrow, Exit };
namespace icons {
struct Point {double x,y;};
enum class Fill { None, White, Black };
struct Shape {std::vector<Point> points;Fill fill=Fill::White;bool outline=true;};
using Geometry=std::vector<Shape>;
inline constexpr double outlineRadius=.8;
inline constexpr double pi=3.14159265358979323846;
inline double cross(Point a,Point b,Point c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
inline double area(std::vector<Point> const& points){double sum=0;for(size_t i=0;i<points.size();++i){auto a=points[i],b=points[(i+1)%points.size()];sum+=a.x*b.y-a.y*b.x;}return sum/2;}
// DrawNode's triangle fan is unsuitable for concave glyphs. Triangulate the
// actual contours, so pluses, arrows and the reset arc keep their cutouts.
inline std::vector<std::array<Point,3>> triangles(std::vector<Point> const& points){
    std::vector<std::array<Point,3>> result;if(points.size()<3)return result;
    std::vector<int> remaining;for(int i=0;i<(int)points.size();++i)remaining.push_back(i);if(area(points)<0)std::reverse(remaining.begin(),remaining.end());
    while(remaining.size()>3){bool found=false;for(size_t i=0;i<remaining.size();++i){auto a=points[remaining[(i+remaining.size()-1)%remaining.size()]],b=points[remaining[i]],c=points[remaining[(i+1)%remaining.size()]];if(cross(a,b,c)<=1e-8)continue;bool occupied=false;
            for(auto index:remaining){auto p=points[index];if((p.x==a.x&&p.y==a.y)||(p.x==b.x&&p.y==b.y)||(p.x==c.x&&p.y==c.y))continue;if(cross(a,b,p)>=-1e-8&&cross(b,c,p)>=-1e-8&&cross(c,a,p)>=-1e-8){occupied=true;break;}}
            if(!occupied){result.push_back({a,b,c});remaining.erase(remaining.begin()+i);found=true;break;}}
        if(!found)return {};}
    if(remaining.size()==3)result.push_back({points[remaining[0]],points[remaining[1]],points[remaining[2]]});return result;
}
inline std::vector<Point> circle(double x,double y,double radius,int count=40){std::vector<Point> out;for(int i=0;i<count;++i){double a=2*pi*i/count;out.push_back({x+radius*std::cos(a),y+radius*std::sin(a)});}return out;}
inline void polygon(Geometry& g,std::initializer_list<Point> points,Fill fill=Fill::White,bool outline=true){g.push_back({points,fill,outline});}
inline void rectangle(Geometry& g,double x,double y,double w,double h,Fill fill=Fill::White,bool outline=true){polygon(g,{{x,y},{x+w,y},{x+w,y+h},{x,y+h}},fill,outline);}
inline void expand(Geometry& g){polygon(g,{{3,29},{18,29},{3,14}});polygon(g,{{29,3},{14,3},{29,18}});}
inline Geometry geometry(ButtonIcon kind){
    Geometry g;
    switch(kind){
        case ButtonIcon::Expand:expand(g);break;
        case ButtonIcon::Collapse:
            polygon(g,{{2,16},{16,30},{16,16}});polygon(g,{{16,16},{30,16},{16,2}});break;
        case ButtonIcon::Cog:{
            std::vector<Point> outer,inner;for(int tooth=0;tooth<10;++tooth)for(int step=0;step<4;++step){double degrees=tooth*36+std::array<double,4>{-16,-10,10,16}[step];double a=degrees*pi/180,r=(step==1||step==2)?12.3:9.8;outer.push_back({16+r*std::cos(a),16+r*std::sin(a)});inner.push_back({16+4.2*std::cos(a),16+4.2*std::sin(a)});}
            for(size_t i=0;i<outer.size();++i){size_t j=(i+1)%outer.size();g.push_back({{outer[i],outer[j],inner[j],inner[i]},Fill::White,false});}g.push_back({outer,Fill::None,true});g.push_back({inner,Fill::None,true});break;}
        case ButtonIcon::Reset:{
            std::vector<Point> points;auto polar=[](double r,double a){a*=pi/180;return Point{15.5+r*std::cos(a),16+r*std::sin(a)};};
            for(int i=0;i<=40;++i)points.push_back(polar(11.7,270-240.*i/40));
            points.push_back({27.2,23.3});points.push_back({29.5,10.1});points.push_back({17.8,13.1});
            for(int i=0;i<=40;++i)points.push_back(polar(6.4,30+240.*i/40));g.push_back({points});break;}
        case ButtonIcon::Warp:
            rectangle(g,6.5,6.5,19,3.2,Fill::White,false);rectangle(g,6.5,22.3,19,3.2,Fill::White,false);rectangle(g,6.5,6.5,3.2,19,Fill::White,false);rectangle(g,22.3,6.5,3.2,19,Fill::White,false);
            rectangle(g,6.5,6.5,19,19,Fill::None);rectangle(g,9.7,9.7,12.6,12.6,Fill::None);
            for(double x:{3.5,21.5})for(double y:{3.5,21.5})rectangle(g,x,y,7,7);break;
        case ButtonIcon::Fit:{
            expand(g);std::vector<Point> eye;for(int i=0;i<=20;++i){double t=i/20.;eye.push_back({3+26*t,16+26*t*(1-t)});}for(int i=19;i>=1;--i){double t=i/20.;eye.push_back({3+26*t,16-26*t*(1-t)});}g.push_back({eye});g.push_back({circle(16,16,3.7),Fill::Black,false});g.push_back({circle(17.1,17.2,1.05),Fill::White,false});break;}
        case ButtonIcon::EditorZoom:
            expand(g);polygon(g,{{5.2,7.8},{23.2,25.8},{26.8,22.2},{8.8,4.2}});polygon(g,{{23.2,25.8},{26,28.6},{29.6,25},{26.8,22.2}});polygon(g,{{2,1.5},{5.2,7.8},{8.8,4.2}});polygon(g,{{2,1.5},{3.2,4.3},{4.9,2.6}},Fill::Black,false);break;
        case ButtonIcon::Plus:
            polygon(g,{{13,29},{19,29},{19,19},{29,19},{29,13},{19,13},{19,3},{13,3},{13,13},{3,13},{3,19},{13,19}});break;
        case ButtonIcon::Minus:rectangle(g,3,13,26,6);break;
        case ButtonIcon::Grid:
            rectangle(g,8,3,4,26,Fill::White,false);rectangle(g,20,3,4,26,Fill::White,false);rectangle(g,3,8,26,4,Fill::White,false);rectangle(g,3,20,26,4,Fill::White,false);
            polygon(g,{{8,29},{12,29},{12,24},{20,24},{20,29},{24,29},{24,24},{29,24},{29,20},{24,20},{24,12},{29,12},{29,8},{24,8},{24,3},{20,3},{20,8},{12,8},{12,3},{8,3},{8,8},{3,8},{3,12},{8,12},{8,20},{3,20},{3,24},{8,24}},Fill::None);rectangle(g,12,12,8,8,Fill::None);break;
        case ButtonIcon::Play:polygon(g,{{10.5,3},{27.5,16},{10.5,29}});break;
        case ButtonIcon::Pause:rectangle(g,7.5,4,5.5,24);rectangle(g,19,4,5.5,24);break;
        case ButtonIcon::Switch:
            polygon(g,{{27.5,19},{13.5,19},{13.5,14},{3,22},{13.5,30},{13.5,25},{27.5,25}});
            polygon(g,{{4.5,7},{18.5,7},{18.5,2},{29,10},{18.5,18},{18.5,13},{4.5,13}});break;
        case ButtonIcon::Back:
            polygon(g,{{3,12},{18,12},{18,5},{29,16},{18,27},{18,20},{3,20}});break;
        default:break;
    }
    return g;
}
}
}
