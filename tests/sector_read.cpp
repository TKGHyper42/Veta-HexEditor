#include "../src/read_sources.hpp"
#include <iostream>
int main(int argc,char** argv){
    if(argc!=4)return 2;
    try{
        const auto id=std::stoul(argv[1]);
        const auto offset=std::stoull(argv[2]);
        const auto sector=std::stoul(argv[3]);
        veta::ensure(sector>=512 && sector<=4096 && !(sector&(sector-1)),"Sector no valido.");
        auto data=veta::diskRange(id,offset,sector);
        std::cout<<"PASS read-only physical sector: "<<data.size()<<" bytes\n";
        return data.size()==sector?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
