#pragma once
#include "document.hpp"
#include <bcrypt.h>
#include <cmath>
#include <array>
#include <atomic>
#include <sstream>
#include <iomanip>
#include <bit>
#include <optional>
#include <cwchar>
namespace veta {
inline std::wstring hex(U value,int width=2){
 constexpr wchar_t digits[]=L"0123456789ABCDEF";wchar_t buffer[16];int i=16;
 do{buffer[--i]=digits[value&15];value>>=4;}while(value);
 while(i>0&&16-i<width)buffer[--i]=L'0';return {buffer+i,buffer+16};
}
inline int digit(wchar_t c){if(c>=L'0'&&c<=L'9')return c-L'0';c=towupper(c);return c>=L'A'&&c<=L'F'?c-L'A'+10:-1;}
struct Pattern{Bytes data,mask;};
inline Pattern pattern(std::wstring text,bool wild){
 Pattern p;std::wstring t;for(auto c:text)if(!iswspace(c))t+=c;
 ensure(!t.empty()&&t.size()%2==0&&t.size()<=65536,"Introduce pares hexadecimales.");
 for(size_t i=0;i<t.size();i+=2){int v=0,m=0;for(int k=0;k<2;k++){int n=digit(t[i+k]);ensure(n>=0||(wild&&t[i+k]==L'?'),"Digito hexadecimal no valido.");v=(v<<4)|std::max(n,0);m=(m<<4)|(n>=0?15:0);}p.data.push_back(v);p.mask.push_back(m);}return p;
}
inline std::optional<U> find(const State& s,const Pattern& p,U start,bool back,const std::atomic_bool& stop){
 if(p.data.empty()||s.size<p.data.size())return {};U last=s.size-p.data.size();if(!back && start>last)return {};
 U at=std::min(start,last);Bytes buf((1<<17)+p.data.size());
 while(!stop){U lo=back?(at>131071?at-131071:0):at,hi=back?at:std::min(last,at+131071);size_t count=size_t(hi-lo+1);
  s.read(lo,buf.data(),count+p.data.size()-1);
  for(size_t i=0;i<count;i++){size_t pos=back?count-i-1:i;if((buf[pos]&p.mask[0])!=p.data[0])continue;
   size_t j=1;while(j<p.data.size()&&(buf[pos+j]&p.mask[j])==p.data[j])++j;if(j==p.data.size())return lo+pos;}
  if(back){if(!lo)break;at=lo-1;}else{if(hi==last)break;at=hi+1;}
 }return {};
}
inline U integer(const unsigned char* data,size_t n,bool big){U v=0;for(size_t i=0;i<n;i++)v=(v<<8)|data[big?i:n-1-i];return v;}
inline int64_t signedValue(U u,int bits){if(bits<64 && (u&(U(1)<<(bits-1))))u|=(~U(0)<<bits);return std::bit_cast<int64_t>(u);}
inline double half(uint16_t n){int e=n>>10&31,m=n&1023;double v=e==31?(m?NAN:INFINITY):e?std::ldexp(1+m/1024.,e-15):std::ldexp(double(m),-24);return n&32768?-v:v;}
inline std::wstring floatText(double v){std::wostringstream s;s<<std::setprecision(12)<<v;return s.str();}
using Rows=std::vector<std::pair<std::wstring,std::wstring>>;
inline Rows inspect(const State& s,U at,bool be){
 Rows r;if(at>=s.size)return r;unsigned char b[16]={};size_t n=size_t(std::min<U>(16,s.size-at));s.read(at,b,n);
 std::wstring bits;for(int k=7;k>=0;k--)bits+=b[0]&(1<<k)?L'1':L'0';r.push_back({L"Binario",bits});r.push_back({L"Hex",hex(b[0])});
 for(int k:{1,2,3,4,8})if(n>=size_t(k)){auto u=integer(b,k,be);auto width=std::to_wstring(8*k);r.push_back({L"UInt"+width,std::to_wstring(u)});r.push_back({L"Int"+width,std::to_wstring(signedValue(u,8*k))});}
 if(n>=2)r.push_back({L"Float16",floatText(half(integer(b,2,be)))});
 if(n>=4)r.push_back({L"Float32",floatText(std::bit_cast<float>(uint32_t(integer(b,4,be))))});
 if(n>=8)r.push_back({L"Float64",floatText(std::bit_cast<double>(integer(b,8,be)))});
 r.push_back({L"ASCII",b[0]>=32&&b[0]<127?std::wstring(1,wchar_t(b[0])):L"·"});
 if(n>=2)r.push_back({L"UTF-16",L"U+"+hex(integer(b,2,be),4)});
 U leb=0;for(size_t j=0;j<n&&j<10;j++){if(j==9&&(b[j]&0xfe))break;leb|=U(b[j]&127)<<(7*j);if(!(b[j]&128)){r.push_back({L"ULEB128",std::to_wstring(leb)});break;}}
 U sv=0;for(size_t j=0;j<n&&j<10;j++){auto v=b[j];if(j==9&&v!=0&&v!=127)break;sv|=U(v&127)<<(7*j);if(!(v&128)){if((v&64)&&j<9)sv|=(~U(0))<<(7*(j+1));r.push_back({L"SLEB128",std::to_wstring(std::bit_cast<int64_t>(sv))});break;}}
 if(n>=4){U ticks=(integer(b,4,be)+11644473600ULL)*10000000ULL;FILETIME ft={DWORD(ticks),DWORD(ticks>>32)};SYSTEMTIME st{};if(FileTimeToSystemTime(&ft,&st)){wchar_t t[40];swprintf(t,40,L"%04u-%02u-%02u %02u:%02u:%02u",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond);r.push_back({L"Unix UTC",t});}}
 if(n==16){std::wstring g=hex(integer(b,4,be),8)+L"-"+hex(integer(b+4,2,be),4)+L"-"+hex(integer(b+6,2,be),4)+L"-";for(int i=8;i<16;i++){if(i==10)g+=L'-';g+=hex(b[i]);}r.push_back({L"GUID",g});}return r;
}
struct Hash{BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE h=nullptr;Bytes obj,result;
 Hash(const wchar_t* name){ensure(BCryptOpenAlgorithmProvider(&alg,name,nullptr,0)>=0,"Algoritmo no disponible.");DWORD n=0,l=0;auto prop=[&](const wchar_t* key){ensure(BCryptGetProperty(alg,key,(PUCHAR)&n,4,&l,0)>=0,"Error de algoritmo.");return n;};obj.resize(prop(BCRYPT_OBJECT_LENGTH));result.resize(prop(BCRYPT_HASH_LENGTH));ensure(BCryptCreateHash(alg,&h,obj.data(),DWORD(obj.size()),nullptr,0,0)>=0,"Error al iniciar hash.");}
 ~Hash(){if(h)BCryptDestroyHash(h);if(alg)BCryptCloseAlgorithmProvider(alg,0);}
};
inline std::wstring analyze(const State& s,U start,U n,bool hashes,const std::atomic_bool& stop){
 std::array<U,256> freq{};std::vector<std::unique_ptr<Hash>> hs;unsigned crc=~0u,cc=~0u,crc16=0,a=1,b=0;
 const wchar_t* names[]={L"MD5",L"SHA1",L"SHA256",L"SHA512"};if(hashes)for(auto name:names)hs.emplace_back(std::make_unique<Hash>(name));
 static const auto tables=[](){std::array<std::array<unsigned,256>,3> t{};unsigned poly[]={0xedb88320,0x82f63b78,0xa001};for(int i=0;i<3;i++)for(unsigned k=0;k<256;k++){unsigned v=k;for(int j=0;j<8;j++)v=(v>>1)^((v&1)?poly[i]:0);t[i][k]=v;}return t;}();
 Bytes buf(1<<20);for(U off=0;off<n;){ensure(!stop,"Cancelado.");DWORD k=DWORD(std::min<U>(buf.size(),n-off));s.read(start+off,buf.data(),k);
  if(hashes){for(auto& h:hs)ensure(BCryptHashData(h->h,buf.data(),k,0)>=0,"Error hash.");for(DWORD j=0;j<k;j++){int v=buf[j];crc=(crc>>8)^tables[0][(crc^v)&255];cc=(cc>>8)^tables[1][(cc^v)&255];crc16=(crc16>>8)^tables[2][(crc16^v)&255];a=(a+v)%65521;b=(b+a)%65521;}}
  else for(DWORD j=0;j<k;j++)++freq[buf[j]];off+=k;}
 std::wostringstream o;
 if(hashes){o<<L"CRC16/ARC  "<<hex(crc16,4)<<L"\r\nCRC32  "<<hex(~crc,8)<<L"\r\nCRC32C  "<<hex(~cc,8)<<L"\r\nAdler-32  "<<hex((b<<16)|a,8);for(size_t i=0;i<hs.size();i++){auto& h=*hs[i];ensure(BCryptFinishHash(h.h,h.result.data(),DWORD(h.result.size()),0)>=0,"Error hash.");o<<L"\r\n"<<names[i]<<L"  ";for(auto v:h.result)o<<hex(v);} }
 else{double entropy=0;U peak=*std::max_element(freq.begin(),freq.end());for(auto k:freq)if(k){double p=double(k)/n;entropy-=p*std::log2(p);}
 o<<L"Bytes: "<<n<<L"\r\nEntropía: "<<floatText(entropy)<<L" bits/byte\r\n";for(int i=0;i<256;i++)o<<L"\r\n"<<hex(i)<<L"   "<<freq[i]<<L"   "<<std::wstring(peak?size_t(28.*freq[i]/peak):0,L'■');}return o.str();
}
inline std::optional<U> diff(const State& a,const State& b,U a0,U b0,U n,const std::atomic_bool& stop){
 Bytes x(1<<18),y(x.size());U k=0,common=std::min({a.size-a0,b.size-b0,n});for(;k<common;){ensure(!stop,"Cancelado.");size_t m=size_t(std::min<U>(x.size(),common-k));a.read(a0+k,x.data(),m);b.read(b0+k,y.data(),m);auto it=std::mismatch(x.begin(),x.begin()+m,y.begin());if(it.first!=x.begin()+m)return k+(it.first-x.begin());k+=m;}if(common<n && a.size-a0!=b.size-b0)return common;return {};
}
}
