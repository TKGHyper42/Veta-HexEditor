#include "../src/read_sources.hpp"
#include <iostream>
int main(int argc,char** argv){
 if(argc!=2)return 2;
 try {veta::allowDisk(std::stoul(argv[1]));}
 catch(const std::exception& ex){
     std::cout<<ex.what()<<"\n";
     return std::string(ex.what())=="El disco contiene P: y esta bloqueado."?0:1;
 }
 std::cerr<<"El proveedor admitio el disco protegido.\n";return 1;
}
