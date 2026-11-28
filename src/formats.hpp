#pragma once
#include <wincrypt.h>
#include <map>
namespace veta {
inline std::wstring formatBytes(const Bytes& b,std::wstring fmt){
 if(fmt==L"base64"){DWORD n=0;if(b.empty())return {};ensure(CryptBinaryToStringW(b.data(),DWORD(b.size()),CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,nullptr,&n),"Base64.");std::wstring o(n,0);ensure(CryptBinaryToStringW(b.data(),DWORD(b.size()),CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,o.data(),&n),"Base64.");o.resize(n);return o;}
 std::wstring o;if(fmt==L"ihex"||fmt==L"srec"){auto record=[&](int type,U addr,int ab,const unsigned char* p,int n){unsigned sum=0;auto put=[&](int v){sum+=v&255;o+=hex(v&255);};
 if(fmt==L"ihex"){o+=L":";put(n);put(addr>>8);put(addr);put(type);}else{o+=L"S"+std::to_wstring(type);put(n+ab+1);for(int i=ab-1;i>=0;i--)put(addr>>(8*i));}
 for(int i=0;i<n;i++)put(p[i]);o+=hex((fmt==L"ihex"?-sum:~sum)&255)+L"\r\n";};
 for(size_t i=0;i<b.size();i+=16){if(fmt==L"ihex"&&i&&!(i&65535)){unsigned char a[]={static_cast<unsigned char>(i>>24),static_cast<unsigned char>(i>>16)};record(4,0,2,a,2);}record(fmt==L"ihex"?0:3,i,fmt==L"ihex"?2:4,b.data()+i,int(std::min<size_t>(16,b.size()-i)));}
 record(fmt==L"ihex"?1:7,0,fmt==L"ihex"?2:4,nullptr,0);return o;}
 std::map<std::wstring,std::pair<std::wstring,std::wstring>> forms={{L"hex",{L"",L""}},{L"c",{L"unsigned char data[] = {",L"};"}},{L"cpp",{L"const unsigned char data[] = {",L"};"}},{L"cs",{L"byte[] data = new byte[] {",L"};"}},{L"py",{L"data = bytes([",L"])"}},{L"rust",{L"const DATA: &[u8] = &[",L"];"}},{L"java",{L"byte[] data = {",L"};"}}};
 ensure(forms.count(fmt),"Formato desconocido.");o=forms[fmt].first;for(size_t i=0;i<b.size();i++){if(i)o+=fmt==L"hex"?L" ":L", ";if(i&&!(i%16))o+=L"\r\n";if(fmt==L"java")o+=L"(byte)";if(fmt!=L"hex")o+=L"0x";o+=hex(b[i]);}return o+forms[fmt].second;
}
inline Bytes parseFormat(const std::wstring& t,const std::wstring& fmt){
 if(fmt==L"hex"){Bytes out;int high=-1;for(auto c:t){if(iswspace(c))continue;int x=digit(c);ensure(x>=0,"Digito hexadecimal no valido.");if(high<0)high=x;else{out.push_back((high<<4)|x);high=-1;}}ensure(high<0,"Falta un nibble.");return out;}
 if(fmt==L"base64"){if(t.empty())return {};DWORD n=0;ensure(CryptStringToBinaryW(t.data(),DWORD(t.size()),CRYPT_STRING_BASE64,nullptr,&n,nullptr,nullptr),"Base64 no valido.");Bytes out(n);ensure(CryptStringToBinaryW(t.data(),DWORD(t.size()),CRYPT_STRING_BASE64,out.data(),&n,nullptr,nullptr),"Base64 no valido.");return out;}
 if(fmt==L"ihex"||fmt==L"srec"){
  Bytes b;std::wistringstream stream(t);std::wstring line;U base=0;bool eof=false;while(std::getline(stream,line)){if(!line.empty()&&line.back()==L'\r')line.pop_back();if(line.empty())continue;ensure(!eof,"Datos tras fin de archivo.");
  bool ih=fmt==L"ihex";ensure(ih?line[0]==L':':line.size()>2&&line[0]==L'S',"Registro no valido.");int type=ih?0:digit(line[1]);auto rec=pattern(line.substr(ih?1:2),false).data;unsigned sum=0;for(auto v:rec)sum+=v;ensure((sum&255)==(ih?0:255),"Checksum de registro incorrecto.");
  U addr=0;size_t from=0,count=0;
  if(ih){ensure(rec.size()>=5&&rec.size()==size_t(rec[0])+5,"Longitud Intel HEX incorrecta.");addr=(rec[1]<<8)|rec[2];type=rec[3];from=4;count=rec[0];
   if(type==1){ensure(!addr&&!count,"EOF no valido.");eof=true;continue;}if(type==2||type==4){ensure(count==2&&!addr,"Direccion extendida no valida.");base=U((rec[4]<<8)|rec[5])<<(type==2?4:16);continue;}if(type==3||type==5){ensure(count==4,"Registro de ejecucion incorrecto.");continue;}ensure(type==0,"Tipo Intel HEX desconocido.");addr+=base;
  }else{ensure(rec.size()>=2&&rec.size()==size_t(rec[0])+1,"Longitud S-record incorrecta.");int ab=(type==1||type==9||type==0||type==5)?2:(type==2||type==8||type==6)?3:4;ensure(rec.size()>=size_t(ab+2) && type>=0&&type<=9&&type!=4,"Tipo S-record incorrecto.");addr=integer(rec.data()+1,ab,true);from=1+ab;count=rec.size()-from-1;if(type>=7){eof=true;continue;}if(type==0||type==5||type==6)continue;}
  ensure(addr+count<=64ull*1024*1024,"Imagen dispersa de texto superior a 64 MiB.");if(b.size()<addr+count)b.resize(addr+count,0xff);std::copy_n(rec.begin()+from,count,b.begin()+addr);
  }ensure(eof,"Falta registro de fin.");return b;
 }
 ensure(fmt==L"c"||fmt==L"cpp"||fmt==L"cs"||fmt==L"java"||fmt==L"rust"||fmt==L"py","Formato desconocido.");
 Bytes b;for(size_t p=0;(p=t.find(L"0x",p))!=t.npos;){ensure(p+3<t.size()&&digit(t[p+2])>=0&&digit(t[p+3])>=0&&(p+4>=t.size()||digit(t[p+4])<0),"Literal 0xNN no valido.");b.push_back((digit(t[p+2])<<4)|digit(t[p+3]));p+=4;}ensure(!b.empty()||t.find_first_of(L"{[")!=t.npos,"Se esperaban literales 0xNN.");return b;
}
}
