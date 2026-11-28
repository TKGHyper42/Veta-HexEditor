// The toolbar is owner-drawn. Its tooltip uses the same palette as the editor.
static HWND toolTipWindow=nullptr;
static int hoverTool=-1;
static const wchar_t* toolHint(int cmd){
    switch(cmd){
    case New:return L"Nuevo documento (Ctrl+N)";
    case Open:return L"Abrir archivo (Ctrl+O)";
    case Save:return L"Guardar (Ctrl+S)";
    case Undo:return L"Deshacer (Ctrl+Z)";
    case Redo:return L"Rehacer (Ctrl+Y)";
    case FindHex:return L"Buscar bytes y comodines (Ctrl+F)";
    case Go:return L"Ir a un offset (Ctrl+G)";
    case Hashes:return L"Calcular hashes y checksums";
    default:return L"";
    }
}
static LRESULT CALLBACK tipProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_ERASEBKGND)return 1;
    if(m==WM_PAINT){
        PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);
        auto bg=CreateSolidBrush(pal.panel),edge=CreateSolidBrush(pal.edge);
        FillRect(dc,&r,bg);FrameRect(dc,&r,edge);DeleteObject(bg);DeleteObject(edge);
        wchar_t s[128]{};GetWindowTextW(w,s,128);SetTextColor(dc,pal.fg);SetBkMode(dc,TRANSPARENT);
        auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
        DrawTextW(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);SelectObject(dc,old);EndPaint(w,&ps);return 0;
    }
    return DefWindowProcW(w,m,wp,lp);
}
static void hideTip(){hoverTool=-1;if(toolTipWindow)ShowWindow(toolTipWindow,SW_HIDE);}
static void trackTip(HWND w,int x,int y){
    int index=-1;
    if(!busy&&menu<0&&y>=28&&y<56&&x>=4){
        int right=4;for(size_t i=0;i<tools.size();i++){right+=toolWidth(tools[i].second);if(x<right){index=int(i);break;}}
    }
    if(index==hoverTool)return;hideTip();hoverTool=index;
    TRACKMOUSEEVENT tracking{sizeof(tracking),DWORD(TME_LEAVE|(index>=0?TME_HOVER:0)),w,550};
    TrackMouseEvent(&tracking);
}
static void showTip(HWND w){
    if(hoverTool<0||menu>=0||busy)return;
    if(!toolTipWindow){
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Veta.Tooltip";wc.lpfnWndProc=tipProc;RegisterClassW(&wc);
        toolTipWindow=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,wc.lpszClassName,L"",WS_POPUP,0,0,0,0,w,nullptr,wc.hInstance,nullptr);
    }
    if(!toolTipWindow)return;
    auto caption=toolHint(tools[size_t(hoverTool)].first);SetWindowTextW(toolTipWindow,caption);POINT pos;GetCursorPos(&pos);
    MONITORINFO monitor{sizeof(monitor)};GetMonitorInfoW(MonitorFromPoint(pos,MONITOR_DEFAULTTONEAREST),&monitor);
    int width=MulDiv(224,screenDpi,96),height=MulDiv(28,screenDpi,96);
    SetWindowPos(toolTipWindow,HWND_TOP,std::min(pos.x+10,monitor.rcWork.right-width),std::min(pos.y+18,monitor.rcWork.bottom-height),width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    InvalidateRect(toolTipWindow,nullptr,FALSE);
}
