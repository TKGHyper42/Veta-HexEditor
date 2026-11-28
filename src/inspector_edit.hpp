#pragma once
#include "analysis.hpp"
namespace veta {
inline Bytes pack(U value,size_t n,bool be){Bytes b(n);for(size_t i=0;i<n;i++)b[be?n-i-1:i]=static_cast<unsigned char>(value>>(i*8));return b;}
inline U parseUnsigned(const std::wstring& s,int radix){
    ensure(!s.empty() && s[0]!=L'-' && !iswspace(s[0]),"Valor no valido.");size_t end=0;U n=std::stoull(s,&end,radix);ensure(end==s.size(),"Valor no valido.");return n;
}
inline int64_t parseSigned(const std::wstring& s){size_t n=0;auto v=std::stoll(s,&n);ensure(n==s.size(),"Valor no valido.");return v;}
inline uint16_t toHalf(double x){
    unsigned sign=std::signbit(x)?0x8000:0;double mag=std::abs(x);
    if(std::isnan(mag))return sign|0x7e00;
    if(mag>=65520)return sign|0x7c00;
    if(mag<std::ldexp(1.,-14))return sign|unsigned(std::nearbyint(std::ldexp(mag,24)));
    int exp=std::ilogb(mag);
    return uint16_t(sign|((exp+14)*1024+int(std::nearbyint(std::ldexp(mag,10-exp)))));
}
inline Bytes inspectorBytes(const std::wstring& type,const std::wstring& text,bool be){
    if(type==L"Binario" || type==L"Hex"){auto n=parseUnsigned(text,type==L"Hex"?16:2);ensure(n<=255,"Se requiere un byte.");return pack(n,1,be);}
    if(type.starts_with(L"UInt")||type.starts_with(L"Int")){
        bool sign=type[0]==L'I';int bits=std::stoi(type.substr(sign?3:4));U val;
        if(sign){auto v=parseSigned(text);if(bits<64){int64_t m=int64_t(1)<<(bits-1);ensure(v>=-m&&v<m,"Fuera de rango.");}val=U(v);}
        else {val=parseUnsigned(text,10);ensure(bits==64||val<(U(1)<<bits),"Fuera de rango.");}return pack(val,bits/8,be);
    }
    if(type.starts_with(L"Float")){size_t n=0;double v=std::stod(text,&n);ensure(n==text.size(),"Flotante no valido.");
        if(type==L"Float16")return pack(toHalf(v),2,be);
        if(type==L"Float32")return pack(std::bit_cast<uint32_t>(float(v)),4,be);
        return pack(std::bit_cast<U>(v),8,be);}
    if(type==L"ASCII"){ensure(text.size()==1&&text[0]<128,"Introduce un caracter ASCII.");return pack(text[0],1,be);}
    if(type==L"UTF-16"){auto v=parseUnsigned(text.starts_with(L"U+")?text.substr(2):text,16);ensure(v<=65535,"Unidad UTF-16 fuera de rango.");return pack(v,2,be);}
    if(type==L"ULEB128"||type==L"SLEB128"){Bytes out;bool sign=type==L"SLEB128";U u=sign?U(parseSigned(text)):parseUnsigned(text,10);
        for(;;){auto byte=static_cast<unsigned char>(u&127);u=sign?U(std::bit_cast<int64_t>(u)>>7):u>>7;
            bool done=sign?((u==0&&!(byte&64))||(u==UINT64_MAX&&(byte&64))):u==0;
            out.push_back(byte|(done?0:128));if(done)return out;}
    }
    if(type==L"Unix UTC"){
        ensure(text.size()==19&&text[4]=='-'&&text[7]=='-'&&text[10]==' '&&text[13]==':'&&text[16]==':',"Usa AAAA-MM-DD hh:mm:ss.");
        auto part=[&](int i,int n){auto t=text.substr(i,n);ensure(t.find_first_not_of(L"0123456789")==t.npos,"Fecha no valida.");return WORD(parseUnsigned(t,10));};
        SYSTEMTIME st{};st.wYear=part(0,4);st.wMonth=part(5,2);st.wDay=part(8,2);st.wHour=part(11,2);st.wMinute=part(14,2);st.wSecond=part(17,2);
        FILETIME ft{};ensure(SystemTimeToFileTime(&st,&ft),"Fecha no valida.");U sec=((U(ft.dwHighDateTime)<<32)|ft.dwLowDateTime)/10000000;
        ensure(sec>=11644473600ULL&&sec-11644473600ULL<=UINT32_MAX,"Fuera del intervalo Unix de 32 bits.");return pack(sec-11644473600ULL,4,be);
    }
    ensure(type==L"GUID","Tipo no disponible.");ensure(text.size()==36&&text[8]=='-'&&text[13]=='-'&&text[18]=='-'&&text[23]=='-',"GUID no valido.");
    std::wstring digits;for(auto c:text)if(c!=L'-')digits+=c;auto b=pattern(digits,false).data;ensure(b.size()==16,"GUID no valido.");
    if(!be){std::reverse(b.begin(),b.begin()+4);std::reverse(b.begin()+4,b.begin()+6);std::reverse(b.begin()+6,b.begin()+8);}return b;
}
}
