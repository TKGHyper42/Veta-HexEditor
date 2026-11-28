// This test executable accepts named synthetic files next to itself. The shipped
// executable compiles app.cpp directly and has no access to this exception.
#include <windows.h>
#include <shlobj.h>
#include <string>
#include <filesystem>
static bool isFixturePath(const std::wstring& p){
 wchar_t exe[32768];auto n=GetModuleFileNameW(nullptr,exe,32768);
 if(!n||n==32768)return false;
 auto dir=std::filesystem::path(std::wstring(exe,n)).parent_path();
 if(dir.parent_path()!=(std::filesystem::path(__FILE__).parent_path().parent_path()/L"build"))return false;
 for(auto f:{L"sparse-test.img",L"ui-save.bin",L"ui-compare.bin",L"ui-dump.bin",L"parts",L"parts.1",L"parts.2",L"parts.3",L"merged.bin"})if(p==(dir/f).wstring())return true;
 return false;
}
#define VETA_GUI_FIXTURE
#define wWinMain fixtureAppMain
#include "../src/app.cpp"
#undef wWinMain
static LRESULT CALLBACK dpiHook(int code,WPARAM wp,LPARAM lp){
 if(code>=0){
  auto e=reinterpret_cast<CWPSTRUCT*>(lp);
  if(e->message==WM_APP+214&&!instance::elevated()){
   wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);auto dir=std::filesystem::path(exe).parent_path();
   std::wstring paths;for(auto f:{L"ui-save.bin",L"ui-compare.bin"}){paths+=(dir/f).wstring();paths+=L'\0';}paths+=L'\0';
   auto h=GlobalAlloc(GHND,sizeof(DROPFILES)+paths.size()*sizeof(wchar_t));
   if(auto df=static_cast<DROPFILES*>(GlobalLock(h))){df->pFiles=sizeof(DROPFILES);df->fWide=TRUE;
    memcpy(df+1,paths.data(),paths.size()*sizeof(wchar_t));GlobalUnlock(h);SendMessageW(e->hwnd,WM_DROPFILES,(WPARAM)h,0);}
  }
  if(e->message==WM_APP+213)SetPropW(e->hwnd,L"Veta.Test.Tabs",HANDLE(UINT_PTR(tabs.size())));
  if(e->message==WM_APP+212&&(e->wParam==96||e->wParam==120||e->wParam==144)){
   RECT r;GetWindowRect(e->hwnd,&r);
   SendMessageW(e->hwnd,WM_DPICHANGED,MAKEWPARAM(e->wParam,e->wParam),(LPARAM)&r);
  }
 }
 return CallNextHookEx(nullptr,code,wp,lp);
}
// An elevated integration fixture closes itself after recording only its
// synthetic tab counts. This timer is never linked into Veta.exe.
static void CALLBACK verifyElevation(HWND,UINT,UINT_PTR id,DWORD){
 if(!win||!IsWindowVisible(win))return;
 KillTimer(nullptr,id);
 wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);
 auto folder=std::filesystem::path(exe).parent_path();
 std::ofstream report(folder/L"elevated-result.txt");report<<instance::elevated()<<" "<<tabs.size();
 for(auto& t:tabs)report<<" "<<t.doc.state->size;
 report.close();PostMessageW(win,WM_CLOSE,0,0);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prior,PWSTR args,int mode){
 if(instance::elevated()&&std::wstring_view(args).starts_with(L"--veta-elevate")){
  wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);
  if(std::filesystem::path(exe).parent_path().filename().wstring().starts_with(L"instance-test-"))
   SetTimer(nullptr,0,5000,verifyElevation);
 }
 auto hook=SetWindowsHookExW(WH_CALLWNDPROC,dpiHook,nullptr,GetCurrentThreadId());
 int result=fixtureAppMain(h,prior,args,mode);if(hook)UnhookWindowsHookEx(hook);return result;
}
