#pragma once
#include "document.hpp"
#include <wbemidl.h>
#include <winioctl.h>
#include <vector>
namespace veta {
template<class T>struct ComRef{
 T* p=nullptr;~ComRef(){if(p)p->Release();}ComRef()=default;ComRef(const ComRef&)=delete;
 T* operator->()const{return p;}
};
struct BStr{BSTR p;explicit BStr(const wchar_t* s):p(SysAllocString(s)){ensure(p,"Falta memoria.");}~BStr(){SysFreeString(p);}};
// Ask the storage provider for metadata. Never open the protected volume.
inline void allowDisk(DWORD requested){
 HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 ensure(SUCCEEDED(init)||init==RPC_E_CHANGED_MODE,"COM no disponible.");
 struct Uninit{bool active;~Uninit(){if(active)CoUninitialize();}}done{SUCCEEDED(init)};
 ComRef<IWbemLocator> locator;ComRef<IWbemServices> service;
 ensure(SUCCEEDED(CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_IWbemLocator,(void**)&locator.p)),"Proveedor de almacenamiento no disponible.");
 BStr ns(L"ROOT\\Microsoft\\Windows\\Storage");
 ensure(SUCCEEDED(locator->ConnectServer(ns.p,nullptr,nullptr,nullptr,0,nullptr,nullptr,&service.p)),"Metadatos de discos inaccesibles.");
 ensure(SUCCEEDED(CoSetProxyBlanket(service.p,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE)),"No se pudo consultar almacenamiento.");
 auto number=[&](const std::wstring& query,const wchar_t* prop){
   BStr lang(L"WQL"),sql(query.c_str());ComRef<IEnumWbemClassObject> rows;
   ensure(SUCCEEDED(service->ExecQuery(lang.p,sql.p,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&rows.p)),"Consulta de seguridad fallida.");
   ComRef<IWbemClassObject> row;ULONG count=0;ensure(rows->Next(5000,1,&row.p,&count)==WBEM_S_NO_ERROR&&count==1,"Topologia de disco desconocida.");
   VARIANT value;VariantInit(&value);HRESULT hr=row->Get(prop,0,&value,nullptr,nullptr);
   bool ok=SUCCEEDED(hr)&&(value.vt==VT_I4||value.vt==VT_UI4||value.vt==VT_I2||value.vt==VT_UI2);
   DWORD result=(value.vt==VT_I2||value.vt==VT_UI2)?value.uiVal:value.ulVal;VariantClear(&value);ensure(ok,"Propiedad no disponible.");
   ComRef<IWbemClassObject> extra;ensure(rows->Next(5000,1,&extra.p,&count)==WBEM_S_FALSE&&count==0,"Topologia ambigua.");return result;
 };
 auto bus=[&](DWORD id){return number(L"SELECT BusType FROM MSFT_Disk WHERE Number = "+std::to_wstring(id),L"BusType");};
 // Restrict both ends to direct, individually identifiable transports. Unknown,
 // virtual, RAID and pooled arrangements fail closed.
 auto direct=[](DWORD bus){return bus==BusTypeUsb||bus==BusTypeAta||bus==BusTypeSata||bus==BusTypeNvme||bus==BusTypeSd||bus==BusTypeMmc;};
 DWORD drives=GetLogicalDrives();ensure(drives,"No se pudieron identificar los volumenes.");
 if(drives&(1u<<15)){
 auto protectedDisk=number(L"SELECT DiskNumber FROM MSFT_Partition WHERE DriveLetter = 80",L"DiskNumber");
 ensure(requested!=protectedDisk,"El disco contiene P: y esta bloqueado.");
 auto basic=number(L"SELECT DiskNumber FROM MSFT_Partition WHERE DriveLetter = 80 AND (GptType = '{ebd0a0a2-b9e5-4433-87c0-68b6b72699c7}' OR MbrType = 7 OR MbrType = 12 OR MbrType = 11)",L"DiskNumber");
 ensure(basic==protectedDisk,"No se pudo verificar una particion basica para P:.");
   ensure(direct(bus(protectedDisk)),"Disco protegido virtual, agrupado o desconocido.");
 }
 ensure(direct(bus(requested)),"Topologia virtual, agrupada o desconocida.");
}
inline Bytes diskRange(DWORD id,U offset,size_t length){
 ensure(length&&length<=4*1024*1024&&offset<=U(INT64_MAX)-length,"Intervalo de disco no valido.");
 allowDisk(id);
 std::wstring path=L"\\\\.\\PhysicalDrive"+std::to_wstring(id);
 Handle h(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr));
 ensure(h.value!=INVALID_HANDLE_VALUE,"Windows denego la lectura del disco.");
 STORAGE_DEVICE_NUMBER identity{};DWORD n=0;
 ensure(DeviceIoControl(h.value,IOCTL_STORAGE_GET_DEVICE_NUMBER,nullptr,0,&identity,sizeof(identity),&n,nullptr)&&identity.DeviceType==FILE_DEVICE_DISK&&identity.DeviceNumber==id,"Identidad de disco no verificada.");
 DISK_GEOMETRY geom{};ensure(DeviceIoControl(h.value,IOCTL_DISK_GET_DRIVE_GEOMETRY,nullptr,0,&geom,sizeof(geom),&n,nullptr)&&geom.BytesPerSector,"Geometria no disponible.");
 ensure(offset%geom.BytesPerSector==0&&length%geom.BytesPerSector==0,"Alinea el inicio y la longitud al sector.");
 LARGE_INTEGER pos;pos.QuadPart=offset;ensure(SetFilePointerEx(h.value,pos,nullptr,FILE_BEGIN),"Offset no valido.");
 Bytes out(length);allowDisk(id);ensure(ReadFile(h.value,out.data(),DWORD(length),&n,nullptr)&&n==length,"Lectura incompleta.");return out;
}
inline Bytes processRange(HANDLE process,U address,size_t length){
 ensure(length&&length<=4*1024*1024&&address<=UINTPTR_MAX-length,"Intervalo de memoria no valido.");
 Bytes bytes(length);SIZE_T done=0;ensure(ReadProcessMemory(process,reinterpret_cast<const void*>(uintptr_t(address)),bytes.data(),length,&done)&&done==length,"La region no se puede leer.");return bytes;
}
}
