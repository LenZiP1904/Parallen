#include "IconGeometry.hpp"
#include <fstream>
#include <iomanip>
using namespace parralen;
int main(int argc,char** argv){
    if(argc!=2)return 1;std::ofstream out(argv[1]);if(!out)return 1;out<<std::setprecision(10)<<'[';bool first=true;
    for(auto [label,kind]:std::vector<std::pair<std::string,ButtonIcon>>{{"Expand",ButtonIcon::Expand},{"Collapse",ButtonIcon::Collapse},{"Settings",ButtonIcon::Cog},{"Reset",ButtonIcon::Reset},{"Warp",ButtonIcon::Warp},{"Fit to View",ButtonIcon::Fit},{"Editor Zoom",ButtonIcon::EditorZoom},{"Add",ButtonIcon::Plus},{"Remove",ButtonIcon::Minus},{"Grid",ButtonIcon::Grid},{"Play",ButtonIcon::Play},{"Pause",ButtonIcon::Pause},{"Switch",ButtonIcon::Switch},{"Arrow",ButtonIcon::Back}}){
        if(!first)out<<',';first=false;out<<"{\"label\":\""<<label<<"\",\"shapes\":[";bool shapeFirst=true;
        for(auto const& shape:icons::geometry(kind)){if(!shapeFirst)out<<',';shapeFirst=false;out<<"{\"fill\":"<<int(shape.fill)<<",\"outline\":"<<(shape.outline?"true":"false")<<",\"points\":[";bool pointFirst=true;for(auto p:shape.points){if(!pointFirst)out<<',';pointFirst=false;out<<'['<<p.x<<','<<p.y<<']';}out<<"]}";}out<<"]}";
    }out<<']';return out.good()?0:1;
}
