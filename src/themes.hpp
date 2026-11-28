#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <sstream>
namespace ui {
struct Theme {
    std::wstring name;
    Palette colors;
    bool dark;
};
inline constexpr std::array<COLORREF Palette::*,9> colorMembers={
    &Palette::bg,&Palette::panel,&Palette::bar,&Palette::edge,&Palette::fg,
    &Palette::muted,&Palette::accent,&Palette::sel,&Palette::gold
};
inline constexpr std::array<const wchar_t*,9> colorNames={
    L"Fondo",L"Paneles",L"Barras",L"Bordes",L"Texto",L"Texto secundario",L"Acento",L"Selección",L"Offsets"
};
inline COLORREF parseRGB(std::wstring_view text){
    if(text.starts_with(L'#'))text.remove_prefix(1);
    veta::ensure(text.size()==6,"Usa seis digitos RRGGBB.");
    unsigned rgb=0;
    for(wchar_t ch:text){int d=veta::digit(ch);veta::ensure(d>=0,"Color hexadecimal no valido.");rgb=rgb*16+unsigned(d);}
    return RGB(rgb>>16,rgb>>8,rgb);
}
inline std::wstring rgbText(COLORREF c){
    return veta::hex((GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c),6);
}
inline const std::array<Theme,4>& presets(){
    static const std::array<Theme,4> all={{
        {L"Veta oscuro",{},true},
        {L"Veta claro",{RGB(255,255,255),RGB(242,243,245),RGB(232,233,235),RGB(190,193,197),RGB(30,30,32),RGB(88,88,90),RGB(128,0,32),RGB(235,196,209),RGB(117,75,0)},false},
        {L"Azul noche",{RGB(12,20,32),RGB(18,31,48),RGB(26,45,65),RGB(57,77,97),RGB(226,238,247),RGB(166,189,206),RGB(56,174,181),RGB(28,77,91),RGB(255,199,110)},true},
        {L"Papel",{RGB(249,245,232),RGB(239,233,213),RGB(228,222,200),RGB(159,150,126),RGB(47,46,37),RGB(92,87,68),RGB(34,101,84),RGB(195,220,197),RGB(127,66,28)},false}
    }};
    return all;
}
inline Theme systemTheme(){
    DWORD light=0,size=sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&size);
    return presets()[light?1:0];
}
inline bool validThemeName(const std::wstring& s){
    if(s.empty()||s.size()>48||s.front()==L' '||s.back()==L' ')return false;
    for(auto c:s)if(c<32||wcschr(L".:/\\*?\"<>|",c))return false;
    if(!_wcsicmp(s.c_str(),L"Windows")||!_wcsicmp(s.c_str(),L"Actual"))return false;
    for(const auto& p:presets())if(!_wcsicmp(s.c_str(),p.name.c_str()))return false;
    return true;
}
inline std::filesystem::path themeFile(const std::filesystem::path& dir,const std::wstring& name){
    veta::ensure(validThemeName(name),"Elige un nombre nuevo de 1 a 48 caracteres.");
    return dir/(L"Veta-"+name+L".vtheme");
}
inline Theme readTheme(const std::filesystem::path& path){
    Theme t;auto stem=path.stem().wstring();
    veta::ensure(stem.starts_with(L"Veta-")&&validThemeName(stem.substr(5)),"Nombre de tema no valido.");
    t.name=stem.substr(5);std::ifstream in(path,std::ios::binary);std::string signature,appearance,token;
    veta::ensure(bool(in>>signature>>appearance)&&signature=="VETATHEME1"&&(appearance=="dark"||appearance=="light"),"Tema no valido.");
    t.dark=appearance=="dark";
    for(auto member:colorMembers){veta::ensure(bool(in>>token)&&token.size()==6,"Paleta incompleta.");t.colors.*member=parseRGB(std::wstring(token.begin(),token.end()));}
    veta::ensure(!(in>>token),"Datos sobrantes en el tema.");return t;
}
inline void writeTheme(const std::filesystem::path& dir,const Theme& t,bool replace){
    auto path=themeFile(dir,t.name);std::filesystem::create_directories(dir);
    auto temp=path;temp+=L"."+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".tmp";
    std::ostringstream s;s<<"VETATHEME1 "<<(t.dark?"dark":"light")<<"\n";
    for(auto member:colorMembers){auto color=rgbText(t.colors.*member);s<<std::string(color.begin(),color.end())<<"\n";}
    auto bytes=s.str();{
        veta::Handle h(CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        DWORD n=0;veta::ensure(h.value!=INVALID_HANDLE_VALUE&&WriteFile(h.value,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size()&&FlushFileBuffers(h.value),"No se pudo guardar el tema.");
    }
    auto backup=temp;backup+=L".bak";
    BOOL ok=replace?ReplaceFileW(path.c_str(),temp.c_str(),backup.c_str(),0,nullptr,nullptr):MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH);
    veta::ensure(ok,"No se pudo publicar el tema. Se conserva el temporal.");
}
inline std::vector<Theme> userThemes(const std::filesystem::path& dir){
    std::vector<Theme> list;if(!std::filesystem::exists(dir))return list;
    for(const auto& e:std::filesystem::directory_iterator(dir)){
        if(e.path().extension()!=L".vtheme"||!e.is_regular_file()||e.file_size()>1024)continue;
        try{list.push_back(readTheme(e.path()));}catch(const std::runtime_error&){}
    }
    std::sort(list.begin(),list.end(),[](const Theme& a,const Theme& b){return _wcsicmp(a.name.c_str(),b.name.c_str())<0;});return list;
}
}
