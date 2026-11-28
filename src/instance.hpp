#pragma once
#include <shellapi.h>
namespace instance {
#ifdef VETA_GUI_FIXTURE
constexpr auto mutexName=L"Local\\Veta.HexEditor.Fixture.1";
constexpr auto marker=L"Veta.Fixture.Primary";
#else
constexpr auto mutexName=L"Local\\Veta.HexEditor.Primary.1";
constexpr auto marker=L"Veta.Editor.Primary";
#endif
constexpr ULONG_PTR protocol=0x56455431;
inline HWND primary=nullptr;
inline std::vector<std::wstring> queued;
inline bool elevated(){
 HANDLE raw{};if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&raw))return false;
 veta::Handle token(raw);TOKEN_ELEVATION info{};DWORD size=0;
 return GetTokenInformation(raw,TokenElevation,&info,sizeof(info),&size)&&info.TokenIsElevated;
}
inline BOOL CALLBACK locate(HWND w,LPARAM){
 if(GetPropW(w,marker)){primary=w;return FALSE;}return TRUE;
}
inline bool forward(const std::vector<std::wstring>& files){
 for(int i=0;i<100&&!primary;++i){EnumWindows(locate,0);if(!primary)Sleep(50);}
 if(!primary)return false;
 DWORD pid=0;GetWindowThreadProcessId(primary,&pid);AllowSetForegroundWindow(pid);
 if(IsIconic(primary))ShowWindowAsync(primary,SW_RESTORE);SetForegroundWindow(GetLastActivePopup(primary));
 std::vector<wchar_t> packet;
 for(auto& file:files){packet.insert(packet.end(),file.begin(),file.end());packet.push_back(0);}
 packet.push_back(0);COPYDATASTRUCT data{protocol,DWORD(packet.size()*sizeof(wchar_t)),packet.data()};
 DWORD_PTR reply=0;return SendMessageTimeoutW(primary,WM_COPYDATA,0,(LPARAM)&data,SMTO_ABORTIFHUNG,5000,&reply)&&reply==1;
}
inline bool receive(HWND w,const COPYDATASTRUCT* data){
 if(!data||data->dwData!=protocol||!data->lpData||data->cbData<2||data->cbData>131072||data->cbData%2)return false;
 auto p=static_cast<const wchar_t*>(data->lpData);size_t n=data->cbData/2;
 if(p[n-1]!=0)return false;
 std::vector<std::wstring> request;size_t i=0;
 for(;i<n&&p[i];){size_t len=wcsnlen(p+i,n-i);if(len>=n-i||request.size()+queued.size()>=256)return false;request.emplace_back(p+i,len);i+=len+1;}
 if(i!=n-1)return false;
 queued.insert(queued.end(),request.begin(),request.end());if(!request.empty())SetTimer(w,719,100,nullptr);return true;
}
}
