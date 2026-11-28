#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <limits>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstring>
namespace veta {
using U=uint64_t;
using Bytes=std::vector<unsigned char>;
inline void ensure(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
struct Handle {
 HANDLE value=nullptr;
 explicit Handle(HANDLE h=nullptr):value(h){}
 ~Handle(){if(value && value!=INVALID_HANDLE_VALUE)CloseHandle(value);}
 Handle(const Handle&)=delete; Handle& operator=(const Handle&)=delete;
};
inline void filePath(const std::wstring& p){
#ifdef VETA_GUI_FIXTURE
 if(isFixturePath(p))return;
#endif
 ensure(p.size()>3 && iswalpha(p[0]) && p[1]==L':' && p[2]==L'\\' && towupper(p[0])!=L'P',"Ruta protegida. Elige un archivo local fuera de P:.");
 ensure(p.find_first_of(L":/*?<>|\"",2)==std::wstring::npos,"Ruta no admitida.");
 std::wstring drive=p.substr(0,3);
 ensure(GetDriveTypeW(drive.c_str())==DRIVE_FIXED || GetDriveTypeW(drive.c_str())==DRIVE_REMOVABLE,"Tipo de volumen no admitido.");
 wchar_t volume[128]{},protectedVolume[128]{};
 DWORD letters=GetLogicalDrives();ensure(letters&&GetVolumeNameForVolumeMountPointW(drive.c_str(),volume,128),"Volumen no identificable.");
 if(letters&(1u<<15))ensure(GetVolumeNameForVolumeMountPointW(L"P:\\",protectedVolume,128)&&_wcsicmp(volume,protectedVolume)!=0,"No se pudo descartar el volumen protegido.");
 for(size_t i=3;i<p.size();){
  size_t j=p.find(L'\\',i); std::wstring part=p.substr(i,j==p.npos?p.npos:j-i);
  ensure(!part.empty() && part.back()!=L'.' && part.back()!=L' ',"Componente de ruta no permitido.");
  auto stem=part.substr(0,part.find(L'.')); for(auto& c:stem)c=towupper(c);
  ensure(stem!=L"CON" && stem!=L"NUL" && stem!=L"PRN" && stem!=L"AUX" && stem!=L"CONIN$" && stem!=L"CONOUT$" && !(stem.size()==4 && (stem.substr(0,3)==L"COM"||stem.substr(0,3)==L"LPT")),"Nombre de dispositivo bloqueado.");
  DWORD a=GetFileAttributesW(p.substr(0,j).c_str());
  ensure(a==INVALID_FILE_ATTRIBUTES || !(a&FILE_ATTRIBUTE_REPARSE_POINT),"Enlace o punto de montaje bloqueado.");
  if(j==p.npos)break;i=j+1;
 }
}
struct File {
 Handle h,map; U size=0; BY_HANDLE_FILE_INFORMATION original{};
 mutable std::mutex lock;mutable unsigned char* view=nullptr;mutable U base=0,len=0;
 explicit File(const std::wstring& path):h(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_RANDOM_ACCESS,nullptr)){
  ensure(h.value!=INVALID_HANDLE_VALUE && GetFileType(h.value)==FILE_TYPE_DISK,"No se pudo abrir el archivo.");
  ensure(GetFileInformationByHandle(h.value,&original),"No se pudo leer el tamano.");
  size=(U(original.nFileSizeHigh)<<32)|original.nFileSizeLow;
  if(size){map.value=CreateFileMappingW(h.value,nullptr,PAGE_READONLY,0,0,nullptr);ensure(map.value,"No se pudo crear el mapa.");}
 }
 ~File(){if(view)UnmapViewOfFile(view);}
 void read(U off,unsigned char* dst,size_t n)const{
  ensure(off<=size && n<=size-off,"Lectura fuera de rango.");std::lock_guard<std::mutex> guard(lock);
  while(n){
   if(!view || off<base || off-base>=len){
    if(view){UnmapViewOfFile(view);view=nullptr;}constexpr U window=4ull<<20;base=off/window*window;len=std::min(window,size-base);
    view=(unsigned char*)MapViewOfFile(map.value,FILE_MAP_READ,DWORD(base>>32),DWORD(base),size_t(len));ensure(view,"Error al leer el mapa.");
   }
   size_t k=size_t(std::min<U>(n,len-(off-base)));memcpy(dst,view+off-base,k);dst+=k;off+=k;n-=k;
  }
 }
 bool matches(const std::wstring& path) const{
  Handle now(CreateFileW(path.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr));BY_HANDLE_FILE_INFORMATION z{};
  return now.value!=INVALID_HANDLE_VALUE && GetFileInformationByHandle(now.value,&z) && z.dwVolumeSerialNumber==original.dwVolumeSerialNumber && z.nFileIndexHigh==original.nFileIndexHigh && z.nFileIndexLow==original.nFileIndexLow && !CompareFileTime(&z.ftLastWriteTime,&original.ftLastWriteTime) && z.nFileSizeHigh==original.nFileSizeHigh && z.nFileSizeLow==original.nFileSizeLow;
 }
};
struct Piece{U start,len,end;std::shared_ptr<const Bytes> bytes;};
struct State {
 std::shared_ptr<File> file;std::vector<Piece> pieces;U size=0;
 void append(U start,U len,std::shared_ptr<const Bytes> b){
  if(!len)return;ensure(len<=U(INT64_MAX)-size,"Tamano excesivo.");size+=len;
  if(!pieces.empty() && pieces.back().bytes==b && pieces.back().start+pieces.back().len==start){pieces.back().len+=len;pieces.back().end=size;return;}
  pieces.push_back({start,len,size,std::move(b)});
 }
 template<class F>void visit(U at,U count,F f)const{
  ensure(at<=size && count<=size-at,"Intervalo no valido.");
  auto it=std::upper_bound(pieces.begin(),pieces.end(),at,[](U n,const Piece& p){return n<p.end;});
  while(count){U delta=at-(it->end-it->len),n=std::min(count,it->len-delta);f(*it,delta,n);at+=n;count-=n;++it;}
 }
 void read(U at,unsigned char* out,size_t n)const{visit(at,n,[&](const Piece& p,U d,U k){if(p.bytes)memcpy(out,p.bytes->data()+p.start+d,size_t(k));else file->read(p.start+d,out,size_t(k));out+=k;});}
};
using Snapshot=std::shared_ptr<const State>;
struct Document {
 Snapshot state=std::make_shared<State>(),saved=state;std::vector<Snapshot> undoStack,redoStack;
 std::wstring path;bool readOnly=false;
 void open(const std::wstring& p,bool ro){filePath(p);auto s=std::make_shared<State>();s->file=std::make_shared<File>(p);s->append(0,s->file->size,nullptr);state=s;saved=s;path=p;readOnly=ro;undoStack.clear();redoStack.clear();}
 void edit(U at,U remove,Bytes data){
  ensure(!readOnly,"Documento de solo lectura.");ensure(at<=state->size && remove<=state->size-at,"Seleccion no valida.");if(!remove && data.empty())return;
  auto next=std::make_shared<State>();next->file=state->file;
  auto slice=[&](U x,U n){state->visit(x,n,[&](const Piece& p,U d,U k){next->append(p.start+d,k,p.bytes);});};
  slice(0,at);auto added=std::make_shared<Bytes>(std::move(data));next->append(0,added->size(),added);slice(at+remove,state->size-at-remove);
  undoStack.push_back(state);redoStack.clear();state=next;
 }
 void undo(){if(!undoStack.empty()){redoStack.push_back(state);state=undoStack.back();undoStack.pop_back();}}
 void redo(){if(!redoStack.empty()){undoStack.push_back(state);state=redoStack.back();redoStack.pop_back();}}
};
inline void writeTo(const State& s,HANDLE h,U start,U length){
 Bytes b(1<<20);while(length){DWORD n=DWORD(std::min<U>(length,b.size())),done=0;s.read(start,b.data(),n);ensure(WriteFile(h,b.data(),n,&done,nullptr)&&done==n,"Error de escritura.");start+=n;length-=n;}ensure(FlushFileBuffers(h),"No se pudo confirmar la escritura.");
}
// Keep the handle to the version the user agreed to replace. Sharing permits
// an external rename, which the identity comparison must then detect.
inline std::shared_ptr<File> destination(const std::wstring& path){
 if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return std::make_shared<File>(path);
 DWORD e=GetLastError();ensure(e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND,"Destino inaccesible.");return {};
}
template<typename Writer>
void publish(const std::wstring& path,const std::shared_ptr<File>& expected,bool backup,Writer write){
 auto verify=[&]{if(expected)ensure(expected->matches(path),"El destino ha cambiado. Vuelve a abrir Guardar como.");};
 verify();
 auto temp=path+L".veta-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".tmp";
 {Handle output(CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
  ensure(output.value!=INVALID_HANDLE_VALUE,"No se pudo crear el temporal.");write(output.value);
  ensure(FlushFileBuffers(output.value),"Error al vaciar los buffers.");}
 verify();auto bak=temp+L".bak";
 bool ok=expected?ReplaceFileW(path.c_str(),temp.c_str(),backup?bak.c_str():nullptr,0,nullptr,nullptr):MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH);
 ensure(ok,"No se pudo publicar el archivo. Se conserva el temporal.");
}
inline void save(Document& d,const std::wstring& path,bool backup,const std::shared_ptr<File>& expected){
 filePath(path);bool same=!d.path.empty()&&!_wcsicmp(path.c_str(),d.path.c_str());
 ensure(!same||!d.readOnly,"Documento de solo lectura.");
 if(same&&d.saved->file)ensure(expected && d.saved->file->matches(path),"Origen modificado externamente.");
 publish(path,expected,backup,[&](HANDLE h){writeTo(*d.state,h,0,d.state->size);});
 d.open(path,false);
}
}
