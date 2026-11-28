#include "../src/read_sources.hpp"
#include "../src/revisions.hpp"
#include "../src/inspector_edit.hpp"
#include "../src/formats.hpp"
#include "../src/dialogs.hpp"
#include "../src/preferences.hpp"
#include "../src/themes.hpp"
#include "../src/clipboard.hpp"
#include <winioctl.h>
#include <psapi.h>
#include <chrono>
#include <iostream>
#include <filesystem>
using namespace veta;
int main(){try{
 int checks=0; auto test=[&](bool q,const char* name){ensure(q,name);++checks;std::cout<<"PASS "<<name<<"\n";};
 Document d;test(d.state->size==0,"empty document");d.edit(0,0,{1,2,3});auto initial=d.state;d.edit(1,0,{7,8});d.edit(3,1,{});Bytes want={1,7,8,3},read(4);d.state->read(0,read.data(),4);test(read==want,"insert/delete/read");
 d.undo();d.undo();test(d.state==initial,"undo snapshots");d.redo();d.redo();test(d.state->size==4,"redo");
 std::atomic_bool stop(false);auto match=pattern(L"0? 08",true);test(find(*d.state,match,0,false,stop)==1,"wildcard forward");test(find(*d.state,match,3,true,stop)==1,"wildcard backward");
 test(diff(*d.state,*initial,0,0,UINT64_MAX,stop)==1,"compare");test(!diff(*initial,*initial,0,0,UINT64_MAX,stop),"compare identical");
 unsigned char a[]={0x12,0x34,0xff};test(integer(a,2,true)==0x1234&&integer(a,2,false)==0x3412,"endian");test(signedValue(0xffffff,24)==-1&&half(0x3c00)==1.0,"numeric formats");
 Document numbers;numbers.edit(0,0,{'1','2','3','4','5','6','7','8','9'});auto hashes=analyze(*numbers.state,0,9,true,stop);
 for(auto h:{L"D9E6762DD1C8EAF6D61B3C6192FC408D4D6D5F1176D0C29169BC24E71C3F274AD27FCD5811B313D681F7E55EC02D73D499C95455B6B5BB503ACF574FBA8FFE85",L"BB3D",L"CBF43926",L"E3069283",L"091E01DE",L"25F9E794323B453885F5181F1B624D0B",L"F7C3BC1D808E04732ADF679965CCC34CA7AE3441",L"15E2B0D3C33891EBB0F1EF609EC419420C20E320CE94C65FBC8C3312448EB225"})test(hashes.find(h)!=std::wstring::npos,"published checksum vector");
 Bytes b={0,1,0x10,0xff,0x7e};for(auto f:{L"hex",L"base64",L"ihex",L"srec",L"c",L"cpp",L"cs",L"rust",L"java",L"py"})test(parseFormat(formatBytes(b,f),f)==b,"text-format roundtrip");
 bool threw=false;try{parseFormat(L":0100000002FC\n:00000001FF",L"ihex");}catch(...){threw=true;}test(threw,"bad Intel checksum rejected");
 for(auto p:{L"P:\\forbidden.bin",L"\\\\.\\PhysicalDrive0",L"C:\\x\\..\\NUL",L"\\\\server\\share\\a"}){threw=false;try{filePath(p);}catch(...){threw=true;}test(threw,"unsafe path blocked");}
 auto root=std::filesystem::current_path();ensure(root.parent_path()==(std::filesystem::path(__FILE__).parent_path().parent_path()/L"build"),"Run tests from a new build folder");ui::Settings config;config.columns=24;config.colors.gold=RGB(33,44,55);auto cpath=root/L"test-settings.ini";ui::saveConfig(cpath,config);ui::Settings loaded;test(ui::loadConfig(cpath,loaded)&&loaded.columns==24&&loaded.colors.gold==config.colors.gold,"preference roundtrip");auto p=(root/L"sparse-test.img").wstring();
 const U length=(128ull<<30)+17,mark=length-4;DWORD count=0;
 {Handle f(CreateFileW(p.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(f.value!=INVALID_HANDLE_VALUE,"new sparse file");ensure(DeviceIoControl(f.value,FSCTL_SET_SPARSE,nullptr,0,nullptr,0,&count,nullptr),"NTFS sparse");LARGE_INTEGER pos;pos.QuadPart=mark;ensure(SetFilePointerEx(f.value,pos,nullptr,FILE_BEGIN),"seek");unsigned char sig[]={0xde,0xad,0xbe,0xef};ensure(WriteFile(f.value,sig,4,&count,nullptr)&&count==4,"write sentinel");}
 auto begin=std::chrono::steady_clock::now();auto s=std::make_shared<State>();s->file=std::make_shared<File>(p);s->append(0,s->file->size,nullptr);unsigned char out[4]{};s->read(mark,out,4);test(s->size==length&&integer(out,4,true)==0xdeadbeef,"read 64-bit offset");auto first=std::chrono::steady_clock::now();
 for(int i=0;i<2048;i++)s->read((U(i)*2654435761ull)%(length-128),out,4);
 auto end=std::chrono::steady_clock::now();PROCESS_MEMORY_COUNTERS pm{};GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof pm);test(pm.WorkingSetSize<(50u<<20),"working set below 50 MiB in sparse read benchmark");
 auto newPath=(root/L"saved-test.bin").wstring();{Handle h(CreateFileW(newPath.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(h.value!=INVALID_HANDLE_VALUE,"new fixture");writeTo(*numbers.state,h.value,0,9);}
 File f(newPath);Bytes ff(9);f.read(0,ff.data(),9);test(std::string(ff.begin(),ff.end())=="123456789"&&f.matches(newPath),"write/flush/reopen");
#include "revisions.inc"
#include "themes.inc"
 {Bytes payload={0,65,0,255};auto encoded=asClipboardBinary(payload);test(readClipboardBinary(encoded.data)==payload,"Win32 binary clipboard with nulls");
 auto text=asClipboardText(L"AB 00 CD");test(parseFormat(readClipboardText(text.data),L"hex")==Bytes({171,0,205}),"Win32 Unicode hex interchange");
 {GlobalView v(encoded.data);U invalid=100000;memcpy(v.ptr,&invalid,sizeof(invalid));}
 bool blocked=false;try{readClipboardBinary(encoded.data);}catch(...){blocked=true;}test(blocked,"invalid clipboard size rejected");}
 DWORD high=0;DWORD low=GetCompressedFileSizeW(p.c_str(),&high);std::cout<<"logical_bytes="<<length<<" allocated_bytes="<<((U(high)<<32)|low)<<" open_first_read_ms="<<std::chrono::duration<double,std::milli>(first-begin).count()<<" random_2048_reads_ms="<<std::chrono::duration<double,std::milli>(end-first).count()<<" working_set_bytes="<<pm.WorkingSetSize<<" checks="<<checks<<"\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
