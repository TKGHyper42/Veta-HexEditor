#pragma once
#include <fstream>
#include <filesystem>
namespace ui {
struct Settings{int columns=16,grouping=4,mode=0;bool side=true,left=false,big=false,backup=false;Palette colors{};};
inline std::filesystem::path configPath(){wchar_t exe[32768];DWORD len=GetModuleFileNameW(nullptr,exe,32768);return std::filesystem::path(std::wstring(exe,len)).parent_path()/L"Veta.ini";}
inline void saveConfig(const std::filesystem::path& p,const Settings& s){
 auto target=p; if(std::filesystem::exists(p)) {target=p;target+=L"."+std::to_wstring(GetTickCount64());}
 std::ofstream f(target);veta::ensure(bool(f),"No se pudo guardar la configuracion.");auto c=s.colors;
 f<<"VETA1 "<<s.columns<<" "<<s.grouping<<" "<<s.mode<<" "<<s.side<<" "<<s.left<<" "<<s.big<<" "<<s.backup<<" "<<c.bg<<" "<<c.panel<<" "<<c.bar<<" "<<c.edge<<" "<<c.fg<<" "<<c.muted<<" "<<c.accent<<" "<<c.sel<<" "<<c.gold<<"\n";f.close();veta::ensure(bool(f),"Error de escritura.");
 if(target!=p){auto old=target;old+=L".bak";veta::ensure(ReplaceFileW(p.c_str(),target.c_str(),old.c_str(),0,nullptr,nullptr),"No se pudo aplicar configuracion.");}
}
inline bool loadConfig(const std::filesystem::path& p,Settings& out){std::ifstream f(p);Settings s;std::string id;auto& c=s.colors;
 if(!(f>>id>>s.columns>>s.grouping>>s.mode>>s.side>>s.left>>s.big>>s.backup>>c.bg>>c.panel>>c.bar>>c.edge>>c.fg>>c.muted>>c.accent>>c.sel>>c.gold)||id!="VETA1"||s.columns<4||s.columns>32||s.grouping<1||s.grouping>16||s.mode<0||s.mode>2)return false;out=s;return true;}
}
