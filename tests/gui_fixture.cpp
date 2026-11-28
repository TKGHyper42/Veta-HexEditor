// This test executable accepts named synthetic files next to itself. The shipped
// executable compiles app.cpp directly and has no access to this exception.
#include <windows.h>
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
  if(e->message==WM_APP+212&&(e->wParam==96||e->wParam==120||e->wParam==144)){
   RECT r;GetWindowRect(e->hwnd,&r);
   SendMessageW(e->hwnd,WM_DPICHANGED,MAKEWPARAM(e->wParam,e->wParam),(LPARAM)&r);
  }
 }
 return CallNextHookEx(nullptr,code,wp,lp);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prior,PWSTR args,int mode){
 auto hook=SetWindowsHookExW(WH_CALLWNDPROC,dpiHook,nullptr,GetCurrentThreadId());
 int result=fixtureAppMain(h,prior,args,mode);if(hook)UnhookWindowsHookEx(hook);return result;
}
