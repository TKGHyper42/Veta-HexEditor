HWND floating=nullptr;
int inspectorScroll=0;
void editInspector(size_t index);
void attachInspector(bool toLeft){
    HWND old=floating;floating=nullptr;if(old)DestroyWindow(old);
    inspector=true;leftDock=toLeft;inspectorScroll=0;paintLater();
}
LRESULT CALLBACK inspectorProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    try{
        if(m==WM_CREATE){title(w);return 0;}
        if(m==WM_ERASEBKGND)return 1;
        if(m==WM_PAINT){
            PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);
            auto bg=CreateSolidBrush(pal.panel);FillRect(dc,&r,bg);DeleteObject(bg);
            auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));SetBkMode(dc,TRANSPARENT);
            auto rows=inspect(*tab().doc.state,tab().caret,big);
            SetTextColor(dc,pal.gold);const auto label=big?L"Big-endian ▾":L"Little-endian ▾";TextOutW(dc,10,5,label,int(wcslen(label)));
            for(int i=inspectorScroll;i<int(rows.size());++i){int y=29+(i-inspectorScroll)*21;if(y>r.bottom)break;
                SetTextColor(dc,pal.muted);TextOutW(dc,10,y,rows[i].first.c_str(),int(rows[i].first.size()));
                SetTextColor(dc,pal.fg);TextOutW(dc,100,y,rows[i].second.c_str(),int(rows[i].second.size()));}
            SelectObject(dc,old);EndPaint(w,&ps);return 0;
        }
        if(m==WM_MOUSEWHEEL){inspectorScroll=std::clamp(inspectorScroll-GET_WHEEL_DELTA_WPARAM(wp)/120*3,0,18);InvalidateRect(w,nullptr,FALSE);return 0;}
        if(m==WM_LBUTTONDOWN&&GET_Y_LPARAM(lp)<25){big=!big;paintLater();return 0;}
        if(m==WM_LBUTTONDBLCLK&&GET_Y_LPARAM(lp)>=29&&!busy){editInspector(inspectorScroll+(GET_Y_LPARAM(lp)-29)/21);return 0;}
        if(m==WM_EXITSIZEMOVE){
            POINT pt;GetCursorPos(&pt);RECT r;GetWindowRect(win,&r);
            if(pt.y>=r.top&&pt.y<r.bottom){
                if(abs(pt.x-r.left)<45)attachInspector(true);
                else if(abs(pt.x-r.right)<45)attachInspector(false);
            }
            return 0;
        }
        if(m==WM_CLOSE){attachInspector(leftDock);return 0;}
    }catch(const std::exception& e){status=wide(e.what());paintLater();}
    return DefWindowProcW(w,m,wp,lp);
}
void toggleFloating(){
    if(floating){attachInspector(leftDock);return;}
    WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=inspectorProc;wc.hInstance=GetModuleHandleW(nullptr);
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"Veta.Inspector";RegisterClassW(&wc);
    RECT r;GetWindowRect(win,&r);
    floating=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"Inspector de datos",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        r.left+100,r.top+90,370,565,win,nullptr,wc.hInstance,nullptr);
    ensure(floating,"No se pudo abrir el inspector.");inspector=false;inspectorScroll=0;paintLater();
}
