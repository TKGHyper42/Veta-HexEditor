#pragma once
#include "analysis.hpp"
namespace veta {
struct Replacement { Snapshot result; U count; };
inline Replacement replaceAll(Snapshot input,const Pattern& needle,Bytes replacement,const std::atomic_bool& cancel){
    ensure(!needle.data.empty() && needle.data.size()==needle.mask.size(),"Patron vacio.");
    auto output=std::make_shared<State>(); output->file=input->file;
    auto added=std::make_shared<const Bytes>(std::move(replacement));
    auto copy=[&](U from,U count){input->visit(from,count,[&](const Piece& piece,U delta,U len){
        output->append(piece.start+delta,len,piece.bytes);
    });};
    const size_t width=needle.data.size(), block=256*1024;
    Bytes buffer(block+width-1);
    U cursor=0, unchanged=0, hits=0;
    while(width<=input->size-cursor){
        ensure(!cancel,"Cancelado.");
        size_t count=size_t(std::min<U>(block,input->size-cursor-width+1));
        input->read(cursor,buffer.data(),count+width-1);
        size_t i=0;
        while(i<count){
            size_t j=0;
            while(j<width && (buffer[i+j]&needle.mask[j])==needle.data[j]) ++j;
            if(j!=width){++i;continue;}
            copy(unchanged,cursor+i-unchanged);
            output->append(0,added->size(),added);
            i+=width; unchanged=cursor+i; ++hits;
        }
        cursor+=i;
    }
    ensure(!cancel,"Cancelado.");
    if(!hits)return {input,0};
    copy(unchanged,input->size-unchanged);
    return {output,hits};
}
struct Comparison {
    Snapshot a,b;
    U a0,b0,spanA,spanB;
    U size() const {return std::max(spanA,spanB);}
    std::optional<U> seek(U start,bool backwards,const std::atomic_bool& cancel)const {
        if(!size() || start>=size()) return {};
        Bytes x(1<<16),y(x.size());
        U cursor=start,common=std::min(spanA,spanB);
        while(!cancel){
            if(cursor>=common)return cursor;
            size_t count=size_t(std::min<U>(x.size(),backwards?cursor+1:common-cursor));
            U base=backwards?cursor-count+1:cursor;
            a->read(a0+base,x.data(),count); b->read(b0+base,y.data(),count);
            if(std::memcmp(x.data(),y.data(),count)!=0){
                for(size_t k=0;k<count;k++){size_t i=backwards?count-1-k:k;if(x[i]!=y[i])return base+i;}
            }
            if(backwards){if(!base)break;cursor=base-1;}
            else {cursor+=count;if(cursor==size())break;}
        }
        return {};
    }
};
struct StringRun {
    U start=0;
    unsigned points=0;
    wchar_t high=0;
    std::wstring preview;
    void end(const wchar_t* tag,std::wstring& out,unsigned& hits){
        if(points>=4 && hits<2000){out+=hex(start,16)+L"  "+tag+L"  "+preview+(points>180?L"…":L"")+L"\r\n";++hits;}
        points=0;high=0;preview.clear();
    }
    void feed(wchar_t ch,U offset,const wchar_t* tag,std::wstring& out,unsigned& hits){
        if(high){
            if(ch>=0xdc00&&ch<=0xdfff){if(points<180){preview+=high;preview+=ch;}++points;high=0;return;}
            end(tag,out,hits);
        }
        if(!points)start=offset;
        if(ch>=0xd800&&ch<=0xdbff){high=ch;return;}
        WORD type=0;
        if((ch>=0xdc00&&ch<=0xdfff)||!GetStringTypeW(CT_CTYPE1,&ch,1,&type)||
            !(type&C1_DEFINED)||(type&C1_CNTRL)||ch==0xfffe||ch==0xffff){end(tag,out,hits);return;}
        if(points<180)preview+=ch;
        if(points<UINT_MAX)++points;
    }
};
inline std::wstring strings(const State& s,U from,U length,const std::atomic_bool& cancel){
    std::array<StringRun,5> runs;std::wstring out;unsigned hits=0;
    const wchar_t* labels[]={L"ASCII",L"UTF-16LE",L"UTF-16LE",L"UTF-16BE",L"UTF-16BE"};
    Bytes block(128*1024);unsigned char previous=0;
    for(U off=0;off<length&&hits<2000;){
        ensure(!cancel,"Cancelado.");size_t count=size_t(std::min<U>(block.size(),length-off));s.read(from+off,block.data(),count);
        for(size_t i=0;i<count&&hits<2000;i++){
            auto v=block[i];U pos=from+off+i;
            runs[0].feed(v>=32&&v<127?v:0,pos,labels[0],out,hits);
            if(off+i){int j=1+((pos-1)&1);
                runs[j].feed(wchar_t(previous|(v<<8)),pos-1,labels[j],out,hits);
                runs[j+2].feed(wchar_t((previous<<8)|v),pos-1,labels[j+2],out,hits);}
            previous=v;
        }
        off+=count;
    }
    for(size_t j=0;j<runs.size();j++)runs[j].end(labels[j],out,hits);
    return out;
}
}
