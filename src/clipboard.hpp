#pragma once
#include "analysis.hpp"
namespace veta {
struct ClipboardBlock {
    HGLOBAL data;
    explicit ClipboardBlock(size_t n):data(GlobalAlloc(GMEM_MOVEABLE,n)){ensure(data,"Memoria insuficiente.");}
    ClipboardBlock(const ClipboardBlock&)=delete;
    ClipboardBlock(ClipboardBlock&& b)noexcept:data(b.data){b.data=nullptr;}
    ~ClipboardBlock(){if(data)GlobalFree(data);}
    void publish(UINT format){
        ensure(SetClipboardData(format,data),"Windows no pudo publicar el portapapeles.");data=nullptr;
    }
};
struct GlobalView{
    HGLOBAL block;void* ptr;
    explicit GlobalView(HGLOBAL b):block(b),ptr(b?GlobalLock(b):nullptr){ensure(ptr,"Bloque de portapapeles inaccesible.");}
    ~GlobalView(){GlobalUnlock(block);}
    GlobalView(const GlobalView&)=delete;
};
inline ClipboardBlock asClipboardBinary(const Bytes& bytes){
    ClipboardBlock b(sizeof(U)+bytes.size());
    {GlobalView v(b.data);U n=bytes.size();memcpy(v.ptr,&n,sizeof(n));if(n)memcpy(static_cast<char*>(v.ptr)+sizeof(n),bytes.data(),bytes.size());}
    return b;
}
inline Bytes readClipboardBinary(HGLOBAL handle){
    auto size=GlobalSize(handle);ensure(size>=sizeof(U),"Bloque binario incompleto.");
    GlobalView v(handle);auto data=static_cast<unsigned char*>(v.ptr);
    U n=0;memcpy(&n,data,sizeof(n));ensure(n<=16*1024*1024 && n<=size-sizeof(n),"Longitud de portapapeles no valida.");
    return {data+sizeof(n),data+sizeof(n)+n};
}
inline ClipboardBlock asClipboardText(const std::wstring& s){
    auto size=(s.size()+1)*sizeof(wchar_t);ClipboardBlock b(size);
    {GlobalView v(b.data);memcpy(v.ptr,s.c_str(),size);}return b;
}
inline std::wstring readClipboardText(HGLOBAL h){
    GlobalView v(h);auto p=static_cast<const wchar_t*>(v.ptr);return {p,wcsnlen(p,GlobalSize(h)/sizeof(wchar_t))};
}
}
