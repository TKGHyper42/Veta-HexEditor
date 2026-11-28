#pragma once
#include "themes.hpp"
namespace ui {
struct ThemeEditor{
    Theme current,result;
    std::vector<Theme> choices;
    std::filesystem::path directory;
    HWND list{},name{},appearance{},feedback{};
    std::array<HWND,9> fields{};
    HFONT font{};HBRUSH panel{},background{};
    bool accepted=false,done=false,follow=false;
    UINT dpi=96;
    int px(int value)const{return MulDiv(value,dpi,96);}
    ~ThemeEditor(){DeleteObject(font);DeleteObject(panel);DeleteObject(background);}
    static std::wstring value(HWND control){
        std::wstring s(GetWindowTextLengthW(control)+1,0);int count=GetWindowTextW(control,s.data(),int(s.size()));s.resize(count);return s;
    }
    Theme edits()const{
        Theme theme{value(name),{},SendMessageW(appearance,BM_GETCHECK,0,0)==BST_CHECKED};
        for(size_t i=0;i<fields.size();++i)theme.colors.*colorMembers[i]=parseRGB(value(fields[i]));
        return theme;
    }
    void choose(HWND w,int i){
        if(i<0||size_t(i)>=choices.size())return;
        const auto& t=choices[i];
        SetWindowTextW(name,validThemeName(t.name)?t.name.c_str():L"");
        SendMessageW(appearance,BM_SETCHECK,t.dark?BST_CHECKED:BST_UNCHECKED,0);
        for(size_t n=0;n<fields.size();++n)SetWindowTextW(fields[n],rgbText(t.colors.*colorMembers[n]).c_str());
        follow=(i==1);SetWindowTextW(feedback,L"");InvalidateRect(w,nullptr,FALSE);
    }
    void message(const std::wstring& s){SetWindowTextW(feedback,s.c_str());}
};
inline LRESULT CALLBACK themeProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    auto e=reinterpret_cast<ThemeEditor*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    if(m==WM_NCCREATE){e=static_cast<ThemeEditor*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,LONG_PTR(e));}
    if(!e)return DefWindowProcW(w,m,wp,lp);
    try{
        if(m==WM_CREATE){
            title(w);
            auto control=[&](const wchar_t* cls,const wchar_t* caption,DWORD style,int x,int y,int width,int height,int id){
                HWND child=CreateWindowExW(0,cls,caption,WS_CHILD|WS_VISIBLE|style,e->px(x),e->px(y),e->px(width),e->px(height),w,(HMENU)(INT_PTR)id,nullptr,nullptr);
                veta::ensure(child,"No se pudo crear el control de temas.");SendMessageW(child,WM_SETFONT,(WPARAM)e->font,FALSE);
                SetWindowTheme(child,dark?L"DarkMode_Explorer":L"Explorer",nullptr);return child;
            };
            control(L"STATIC",L"Temas",0,16,12,158,22,0);
            e->list=control(L"LISTBOX",L"",WS_TABSTOP|WS_BORDER|WS_VSCROLL|LBS_NOTIFY,16,38,170,207,101);
            for(const auto& t:e->choices)SendMessageW(e->list,LB_ADDSTRING,0,(LPARAM)t.name.c_str());
            control(L"STATIC",L"Nombre para guardar",0,16,259,170,20,0);
            e->name=control(L"EDIT",L"",WS_TABSTOP|WS_BORDER|ES_AUTOHSCROLL,16,283,170,26,102);
            SendMessageW(e->name,EM_SETLIMITTEXT,48,0);
            e->appearance=control(L"BUTTON",L"Controles oscuros",WS_TABSTOP|BS_AUTOCHECKBOX,16,323,172,27,103);
            for(size_t i=0;i<9;++i){
                int y=14+int(i)*34;
                control(L"STATIC",colorNames[i],0,204,y+3,132,23,0);
                e->fields[i]=control(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER,337,y,97,25,200+int(i));
                SendMessageW(e->fields[i],EM_SETLIMITTEXT,7,0);
            }
            e->feedback=control(L"STATIC",L"",0,16,363,460,37,104);
            control(L"BUTTON",L"Guardar tema",WS_TABSTOP|BS_OWNERDRAW,16,407,123,30,105);
            control(L"BUTTON",L"Aplicar y guardar",WS_TABSTOP|BS_OWNERDRAW,225,407,134,30,IDOK);
            control(L"BUTTON",L"Cancelar",WS_TABSTOP|BS_OWNERDRAW,367,407,94,30,IDCANCEL);
            SendMessageW(e->list,LB_SETCURSEL,e->follow?1:0,0);e->choose(w,e->follow?1:0);return 0;
        }
        if(m==WM_ERASEBKGND){RECT r;GetClientRect(w,&r);FillRect((HDC)wp,&r,e->panel);return 1;}
        if(m==WM_PAINT){
            PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);
            for(size_t i=0;i<9;++i){COLORREF c=pal.edge;try{c=parseRGB(ThemeEditor::value(e->fields[i]));}catch(const std::runtime_error&){}
                int y=14+34*int(i);RECT r{e->px(442),e->px(y),e->px(462),e->px(y+24)};auto b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
            EndPaint(w,&ps);return 0;
        }
        if(m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORLISTBOX||m==WM_CTLCOLOREDIT||m==WM_CTLCOLORBTN){
            HDC dc=(HDC)wp;bool plain=m==WM_CTLCOLORSTATIC||m==WM_CTLCOLORBTN;SetTextColor(dc,pal.fg);SetBkColor(dc,plain?pal.panel:pal.bg);return (LRESULT)(plain?e->panel:e->background);
        }
        if(m==WM_DRAWITEM){auto item=(DRAWITEMSTRUCT*)lp;FillRect(item->hDC,&item->rcItem,e->background);SetTextColor(item->hDC,pal.fg);SetBkMode(item->hDC,TRANSPARENT);
            auto s=ThemeEditor::value(item->hwndItem);DrawTextW(item->hDC,s.c_str(),-1,&item->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(item->itemState&ODS_FOCUS)DrawFocusRect(item->hDC,&item->rcItem);return TRUE;}
        if(m==WM_CLOSE){e->done=true;return 0;}
        if(m==WM_COMMAND){
            int id=LOWORD(wp);
            if(id==IDCANCEL){e->done=true;return 0;}
            if(id==101&&HIWORD(wp)==LBN_SELCHANGE){e->choose(w,int(SendMessageW(e->list,LB_GETCURSEL,0,0)));return 0;}
            if((id>=200&&id<209&&HIWORD(wp)==EN_CHANGE)||id==103){e->follow=false;InvalidateRect(w,nullptr,FALSE);return 0;}
            if(id==IDOK){e->result=e->edits();e->accepted=e->done=true;return 0;}
            if(id==105){
                auto t=e->edits();auto path=themeFile(e->directory,t.name);bool exists=std::filesystem::exists(path);
                std::wstring response;
                if(exists&&!dialog(w,L"Reemplazar tema",L"¿Reemplazar el tema «"+t.name+L"» y conservar una copia?",response,false))return 0;
                writeTheme(e->directory,t,exists);
                auto found=std::find_if(e->choices.begin(),e->choices.end(),[&](auto& old){return !_wcsicmp(old.name.c_str(),t.name.c_str());});
                int index=int(found-e->choices.begin());if(found==e->choices.end()){e->choices.push_back(t);SendMessageW(e->list,LB_ADDSTRING,0,(LPARAM)t.name.c_str());}else *found=t;
                SendMessageW(e->list,LB_SETCURSEL,index,0);e->follow=false;e->message(L"Tema guardado.");return 0;
            }
        }
    }catch(const std::exception& ex){std::string s=ex.what();e->message(std::wstring(s.begin(),s.end()));return 0;}
    return DefWindowProcW(w,m,wp,lp);
}
inline bool editTheme(HWND parent,Theme& t,bool& follow,const std::filesystem::path& directory){
    ThemeEditor e;e.current=t;e.current.name=L"Actual";e.follow=follow;e.directory=directory;e.dpi=GetDpiForWindow(parent);
    e.choices.push_back(e.current);auto windows=systemTheme();windows.name=L"Windows";e.choices.push_back(windows);
    for(auto& preset:presets())e.choices.push_back(preset);for(auto& user:userThemes(directory))e.choices.push_back(user);
    e.panel=CreateSolidBrush(pal.panel);e.background=CreateSolidBrush(pal.bg);e.font=CreateFontW(-e.px(15),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Veta.Themes";wc.lpfnWndProc=themeProc;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
    RECT r,outer{0,0,e.px(480),e.px(451)};GetWindowRect(parent,&r);DWORD style=WS_POPUP|WS_CAPTION|WS_SYSMENU;
    AdjustWindowRectExForDpi(&outer,style,FALSE,WS_EX_DLGMODALFRAME,e.dpi);int width=outer.right-outer.left,height=outer.bottom-outer.top;
    auto w=CreateWindowExW(WS_EX_DLGMODALFRAME,wc.lpszClassName,L"Temas de interfaz",style,r.left+std::max(0L,(r.right-r.left-width)/2),r.top+std::max(0L,(r.bottom-r.top-height)/2),width,height,parent,nullptr,wc.hInstance,&e);
    veta::ensure(w,"No se pudo abrir el editor de temas.");EnableWindow(parent,FALSE);ShowWindow(w,SW_SHOW);SetFocus(e.list);MSG msg;
    while(!e.done&&GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_ESCAPE||msg.wParam==VK_RETURN)){SendMessageW(w,WM_COMMAND,msg.wParam==VK_ESCAPE?IDCANCEL:IDOK,0);continue;}
        if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    EnableWindow(parent,TRUE);DestroyWindow(w);SetActiveWindow(parent);
    if(e.accepted){t=e.result;follow=e.follow;}return e.accepted;
}
}
