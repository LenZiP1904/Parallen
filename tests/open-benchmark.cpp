#include "Core.hpp"
#include <chrono>
#include <iostream>
using namespace parralen;
int main(){
    std::vector<std::string> level;
    constexpr int count=20000;
    for(int i=0;i<count;++i)level.push_back("1,1,2,"+std::to_string(i*30)+",3,15,57,"+std::to_string(i%8000+1)+"."+std::to_string(i%500+8001)+",274,-9.+10,128,1.5,129,1,6,90,21,1004,24,3;");
    auto scan=[&](){std::set<int> used;for(auto const& raw:level)collectReferencedGroups(parse(raw),used);return used;};
    auto expected=scan();
    if(expected.size()!=8500)return 1;
    auto measure=[&](int scans){std::vector<double> times;for(int j=0;j<5;++j){auto begin=std::chrono::steady_clock::now();for(int i=0;i<scans;++i)if(scan()!=expected)throw std::runtime_error("Different group results");times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());}std::sort(times.begin(),times.end());return times[2];};
    auto before=measure(5),after=measure(1);
    std::cout<<"Synthetic "<<count<<" objects, median of five runs: five scans "<<before<<" ms; one scan "<<after<<" ms; speedup "<<before/after<<"x. Identical group results.\n";
}
