#pragma once
#include <dwmapi.h>
#include <uxtheme.h>
namespace ui{
struct Palette{COLORREF bg=RGB(0,0,0),panel=RGB(16,16,16),bar=RGB(21,21,21),edge=RGB(41,41,41),fg=RGB(232,232,232),muted=RGB(160,160,160),accent=RGB(128,0,32),sel=RGB(80,16,32),gold=RGB(212,175,55);};
inline Palette pal;inline bool dark=true;
inline void title(HWND w){BOOL b=dark;DwmSetWindowAttribute(w,20,&b,sizeof(b));DwmSetWindowAttribute(w,34,&pal.edge,4);DwmSetWindowAttribute(w,35,&pal.bar,4);DwmSetWindowAttribute(w,36,&pal.fg,4);}
struct Dialog{std::wstring prompt,value;bool accepted=false,done=false,showText=false,multi=false,report=false,confirm=false;UINT dpi=96;bool picker=false;std::wstring folder;HWND files=nullptr,edit=nullptr;HBRUSH panel=nullptr,base=nullptr;HFONT font=nullptr;};
inline void browseFolder(Dialog& d,const std::wstring& dir){
 auto add=[&](const std::wstring& item){SendMessageW(d.files,LB_ADDSTRING,0,(LPARAM)item.c_str());};
 if(!dir.empty())veta::filePath(dir+(dir.ends_with(L"\\")?L"":L"\\")+L"veta-check");
 d.folder=dir;SendMessageW(d.files,LB_RESETCONTENT,0,0);
 if(dir.empty()){
    DWORD drives=GetLogicalDrives();
    for(int i=0;i<26;++i){if(i==15||!(drives&(1u<<i)))continue;
      std::wstring volume{wchar_t(L'A'+i),L':',L'\\'};
      try{veta::filePath(volume+L"veta-check");add(volume);}catch(const std::runtime_error&){}
    }
 }else{
    add(L"..");WIN32_FIND_DATAW entry{};
    auto prefix=dir+(dir.ends_with(L"\\")?L"":L"\\");
    HANDLE search=FindFirstFileExW((prefix+L"*").c_str(),FindExInfoBasic,&entry,FindExSearchNameMatch,nullptr,0);
    if(search!=INVALID_HANDLE_VALUE){
      do{std::wstring name=entry.cFileName;if(name==L"."||name==L".."||(entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))continue;
         add(name+((entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)?L"\\":L""));}while(FindNextFileW(search,&entry));
      FindClose(search);
    }
    SetWindowTextW(d.edit,prefix.c_str());
 }
}
inline bool pickEntry(Dialog& d,bool activate){
 int i=int(SendMessageW(d.files,LB_GETCURSEL,0,0));if(i==LB_ERR)return false;
 int n=int(SendMessageW(d.files,LB_GETTEXTLEN,i,0));if(n<0)return false;
 std::wstring item(n+1,0);SendMessageW(d.files,LB_GETTEXT,i,(LPARAM)item.data());item.resize(n);
 if(item==L".."){if(activate){auto dir=d.folder;if(dir.size()<=3)dir.clear();else{if(dir.ends_with(L"\\"))dir.pop_back();dir.resize(dir.find_last_of(L'\\')+1);}browseFolder(d,dir);}return false;}
 auto path=d.folder+(d.folder.empty()||d.folder.ends_with(L"\\")?L"":L"\\")+item;
 if(item.ends_with(L"\\")){if(activate)browseFolder(d,path);return false;}
 SetWindowTextW(d.edit,path.c_str());return activate;
}
inline LRESULT CALLBACK dialogProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 auto d=(Dialog*)GetWindowLongPtrW(w,GWLP_USERDATA);if(msg==WM_NCCREATE){d=(Dialog*)((CREATESTRUCTW*)lp)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)d);}if(!d)return DefWindowProcW(w,msg,wp,lp);
 if(msg==WM_CREATE){title(w);RECT r;GetClientRect(w,&r);r.right=MulDiv(r.right,96,d->dpi);r.bottom=MulDiv(r.bottom,96,d->dpi);
 auto ctl=[&](const wchar_t* cls,const wchar_t* text,DWORD style,int x,int y,int width,int ht,int id){auto c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,MulDiv(x,d->dpi,96),MulDiv(y,d->dpi,96),MulDiv(width,d->dpi,96),MulDiv(ht,d->dpi,96),w,(HMENU)(INT_PTR)id,nullptr,nullptr);SendMessageW(c,WM_SETFONT,(WPARAM)d->font,TRUE);SetWindowTheme(c,dark?L"DarkMode_Explorer":L"Explorer",nullptr);return c;};
 ctl(L"STATIC",d->prompt.c_str(),SS_LEFT,18,16,r.right-36,42,0);
 if(d->showText){d->edit=ctl(L"EDIT",d->value.c_str(),WS_TABSTOP|WS_BORDER|(d->multi?ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL:ES_AUTOHSCROLL)|(d->report?ES_READONLY:0),18,60,r.right-36,d->picker?28:r.bottom-123,200);SendMessageW(d->edit,EM_SETLIMITTEXT,8388608,0);if(!d->multi)SendMessageW(d->edit,EM_SETSEL,0,-1);}
 if(d->picker){d->files=ctl(L"LISTBOX",L"",WS_TABSTOP|LBS_NOTIFY|WS_VSCROLL|WS_BORDER,18,96,r.right-36,r.bottom-155,201);browseFolder(*d,L"");}
 ctl(L"BUTTON",d->report?L"Cerrar":L"Aceptar",BS_OWNERDRAW|WS_TABSTOP,r.right-222,r.bottom-46,96,30,IDOK);
 if(!d->report)ctl(L"BUTTON",L"Cancelar",BS_OWNERDRAW|WS_TABSTOP,r.right-114,r.bottom-46,96,30,IDCANCEL);
 return 0;}
 if(msg==WM_DRAWITEM){auto s=(DRAWITEMSTRUCT*)lp;FillRect(s->hDC,&s->rcItem,d->base);SetTextColor(s->hDC,pal.fg);SetBkMode(s->hDC,TRANSPARENT);wchar_t text[64]{};GetWindowTextW(s->hwndItem,text,64);DrawTextW(s->hDC,text,-1,&s->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(s->itemState&ODS_FOCUS)DrawFocusRect(s->hDC,&s->rcItem);return TRUE;}
 if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX){auto dc=(HDC)wp;bool edit=(HWND)lp==d->edit||(HWND)lp==d->files;SetTextColor(dc,pal.fg);SetBkColor(dc,edit?pal.bg:pal.panel);return (LRESULT)(edit?d->base:d->panel);}
 if(msg==WM_ERASEBKGND){RECT r;GetClientRect(w,&r);FillRect((HDC)wp,&r,d->panel);return 1;}
 if(msg==WM_COMMAND&&LOWORD(wp)==201&&(HIWORD(wp)==LBN_DBLCLK||HIWORD(wp)==LBN_SELCHANGE)){
 try{if(pickEntry(*d,HIWORD(wp)==LBN_DBLCLK))SendMessageW(w,WM_COMMAND,IDOK,0);}catch(const std::exception&){MessageBeep(MB_ICONWARNING);}return 0;}
 if(msg==WM_COMMAND && (LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL)){if(LOWORD(wp)==IDOK){if(d->edit&&!d->report){int n=GetWindowTextLengthW(d->edit);std::vector<wchar_t>b(n+1);GetWindowTextW(d->edit,b.data(),n+1);d->value=b.data();}d->accepted=true;}d->done=true;return 0;}
 if(msg==WM_CLOSE){d->done=true;return 0;}return DefWindowProcW(w,msg,wp,lp);
}
inline bool dialog(HWND parent,const std::wstring& caption,const std::wstring& prompt,std::wstring& value,bool input=true,bool report=false,bool picker=false){
 Dialog d;d.dpi=GetDpiForWindow(parent);d.picker=picker;d.prompt=prompt;d.value=value;d.showText=input;d.multi=report;d.report=report;d.base=CreateSolidBrush(pal.bg);d.panel=CreateSolidBrush(pal.panel);d.font=CreateFontW(-MulDiv(16,d.dpi,96),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Veta.Dialog";wc.lpfnWndProc=dialogProc;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
 RECT pr;GetWindowRect(parent,&pr);int width=report||picker?660:540,height=report||picker?480:(input?192:152);
 width=MulDiv(width,d.dpi,96);height=MulDiv(height,d.dpi,96);
 HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,wc.lpszClassName,caption.c_str(),WS_POPUP|WS_CAPTION|WS_SYSMENU,pr.left+std::max(0L,(pr.right-pr.left-width)/2),pr.top+std::max(0L,(pr.bottom-pr.top-height)/2),width,height,parent,nullptr,wc.hInstance,&d);
 if(w){EnableWindow(parent,FALSE);ShowWindow(w,SW_SHOW);SetFocus(d.edit?d.edit:GetDlgItem(w,IDCANCEL));MSG m;
 while(!d.done && GetMessageW(&m,nullptr,0,0)>0){if(m.message==WM_KEYDOWN&&(m.wParam==VK_ESCAPE||m.wParam==VK_RETURN)){if(m.wParam==VK_RETURN&&d.files&&GetFocus()==d.files){SendMessageW(w,WM_COMMAND,MAKEWPARAM(201,LBN_DBLCLK),0);continue;}SendMessageW(w,WM_COMMAND,m.wParam==VK_ESCAPE?IDCANCEL:IDOK,0);continue;}if(!IsDialogMessageW(w,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 EnableWindow(parent,TRUE);DestroyWindow(w);SetActiveWindow(parent);}
 DeleteObject(d.base);DeleteObject(d.panel);DeleteObject(d.font);if(d.accepted)value=d.value;return d.accepted;
}
}
