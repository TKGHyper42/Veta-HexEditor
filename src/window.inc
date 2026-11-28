U hit(int x,int y,bool& asciiHit){bounds();asciiHit=x>=txtX-cell*.3f;int i=0;if(asciiHit)i=int((x-txtX)/cell);else for(;i<cols-1 && x>=hexPos(i+1)-cell*.45f;i++);i=std::clamp(i,0,cols-1);return std::min(tab().doc.state->size,(tab().top+std::max(0,(y-gridY)/int(step)))*cols+i);}
void key(WPARAM k){bool ctrl=GetKeyState(VK_CONTROL)<0,shift=GetKeyState(VK_SHIFT)<0;
 if(k==VK_ESCAPE){if(busy)stop=true;menu=-1;halfByte=false;paintLater();return;}if(busy)return;
 if(k==VK_F10){menu=menu<0?0:-1;highlight=0;paintLater();return;}
 if(menu>=0){if(k==VK_RETURN&&highlight>=0){doCmd(menus[menu][highlight].first);return;}if(k==VK_DOWN||k==VK_UP)highlight=(std::max(highlight,0)+(k==VK_DOWN?1:-1)+int(menus[menu].size()))%menus[menu].size();
 else if((k==VK_LEFT||k==VK_RIGHT)&&menu<7){menu=(menu+(k==VK_RIGHT?1:6))%7;highlight=0;}paintLater();return;}
 if(ctrl){int cmd=0;switch(k){case 'O':cmd=Open;break;case 'N':cmd=New;break;case 'S':cmd=shift?SaveAs:Save;break;case 'W':cmd=Close;break;case 'F':cmd=FindHex;break;case 'H':cmd=ReplaceEvery;break;case 'G':cmd=Go;break;case 'C':cmd=Copy;break;case 'X':cmd=Cut;break;case 'V':cmd=Paste;break;case 'Z':cmd=Undo;break;case 'Y':cmd=Redo;break;case 'B':cmd=Mark;break;case 'A':tab().anchor=0;place(tab().doc.state->size,true);return;case VK_TAB:active=(active+1)%tabs.size();halfByte=false;paintLater();return;}
 if(cmd){doCmd(cmd);return;}}
 if(tab().comparison){if(k==VK_F7)doCmd(shift?PrevDiff:NextDiff);else if(k==VK_UP||k==VK_PRIOR||k==VK_DOWN||k==VK_NEXT){auto& top=tab().top;U n=k==VK_PRIOR||k==VK_NEXT?visible():1;top=k==VK_UP||k==VK_PRIOR?(top>n?top-n:0):std::min(maxTop(),top+n);paintLater();}return;}
 auto& t=tab();U c=t.caret,end=t.doc.state->size;switch(k){
 case VK_F3:doCmd(shift?Prev:Next);break;case VK_DELETE:doCmd(Delete);break;case VK_BACK:if(lo()<hi())apply(lo(),hi()-lo(),{});else if(c)apply(c-1,1,{});break;
 case VK_INSERT:insert=!insert;halfByte=false;break;case VK_TAB:ascii=!ascii;halfByte=false;break;
 case VK_LEFT:place(c?c-1:0,shift);break;case VK_RIGHT:place(std::min(end,c+1),shift);break;
 case VK_UP:place(c>=U(cols)?c-cols:0,shift);break;case VK_DOWN:place(std::min(end,c+cols),shift);break;
 case VK_HOME:place(ctrl?0:c/cols*cols,shift);break;case VK_END:place(ctrl?end:std::min(end,c/cols*cols+cols-1),shift);break;
 case VK_PRIOR:case VK_NEXT:{U n=visible()*cols;place(k==VK_PRIOR?(c>=n?c-n:0):std::min(end,c+n),shift);break;}
 }paintLater();
}
void pressChar(wchar_t c){if(tab().comparison||busy||menu>=0||GetKeyState(VK_CONTROL)<0||GetKeyState(VK_MENU)<0||c<32)return;auto& d=tab().doc;ensure(!d.readOnly,"Documento de solo lectura.");
 unsigned b;if(ascii){if(c>127){status=L"El panel ASCII admite 0x20–0x7F";return;}b=c;}else{int v=digit(c);if(v<0)return;if(!halfByte){high=v;halfByte=true;paintLater();return;}b=16*high+v;halfByte=false;}
 U at=lo(),n=hi()-at;if(!n&&!insert&&at<d.state->size)n=1;apply(at,n,Bytes{(unsigned char)b});status=L"Modificado";
}
void scrollToY(int y){float track=std::max(20.f,float(winH-124)),thumb=std::max(16.f,float(track*double(visible())/(visible()+double(maxTop()))));auto f=std::clamp((y-94-thumb*.5f)/std::max(1.f,track-thumb),0.f,1.f);tab().top=std::min(maxTop(),U(double(maxTop())*f));paintLater();}
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM wp,LPARAM lp){try{
 if(m==WM_NCHITTEST){
  LRESULT hit=0;if(DwmDefWindowProc(w,m,wp,lp,&hit)&&hit!=HTCAPTION&&hit!=HTNOWHERE)return hit;
  hit=DefWindowProcW(w,m,wp,lp);
  if(hit!=HTCAPTION&&hit!=HTNOWHERE)return hit;
  TITLEBARINFOEX titlebar{};titlebar.cbSize=sizeof(titlebar);
  SendMessageW(w,WM_GETTITLEBARINFOEX,0,reinterpret_cast<LPARAM>(&titlebar));
  POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
  for(auto [index,button]:std::array<std::pair<int,int>,3>{{{2,HTMINBUTTON},{3,HTMAXBUTTON},{5,HTCLOSE}}}){
   if(!(titlebar.rgstate[index]&(STATE_SYSTEM_INVISIBLE|STATE_SYSTEM_UNAVAILABLE))&&PtInRect(&titlebar.rgrect[index],pt))return button;
  }
  return hit;
 }
 if(m==WM_DROPFILES){
  HDROP drop=reinterpret_cast<HDROP>(wp);struct FinishDrop{HDROP h;~FinishDrop(){DragFinish(h);}} cleanup{drop};
  UINT count=DragQueryFileW(drop,0xffffffff,nullptr,0);
  ensure(count>0&&count<=256-instance::queued.size(),"Demasiados archivos arrastrados.");
  std::vector<std::wstring> incoming;
  for(UINT i=0;i<count;i++){
   UINT n=DragQueryFileW(drop,i,nullptr,0);ensure(n&&n<=32767,"Ruta arrastrada no valida.");
   std::wstring path(n+1,0);ensure(DragQueryFileW(drop,i,path.data(),n+1)==n,"Ruta incompleta.");path.resize(n);incoming.push_back(std::move(path));
  }
  instance::queued.insert(instance::queued.end(),incoming.begin(),incoming.end());SetTimer(w,719,100,nullptr);return 0;
 }
 if(m==WM_COPYDATA)return instance::receive(w,(COPYDATASTRUCT*)lp);
 if(m==WM_TIMER&&wp==719){
  if(busy||!IsWindowEnabled(w))return 0;
  KillTimer(w,719);auto files=std::move(instance::queued);instance::queued.clear();
  if(instance::elevated()){for(auto it=files.begin();it!=files.end();){if(confirm(L"¿Abrir con permisos de administrador?\r\n"+*it))++it;else it=files.erase(it);}}
  for(const auto& path:files){try{Document d;d.open(path,false);newTab(std::move(d));}catch(const std::exception& e){status=wide(e.what());}}
  paintLater();return 0;}
 if(m==WM_CREATE){win=w;screenDpi=GetDpiForWindow(w);if(!screenDpi)screenDpi=96;title(w);return 0;}
 if((m==WM_SETTINGCHANGE||m==WM_THEMECHANGED)&&themeMode==2){auto selected=systemTheme();dark=selected.dark;pal=selected.colors;title(w);if(floating)title(floating);paintLater();return 0;}
 if(m==WM_DPICHANGED){screenDpi=LOWORD(wp);if(rt)rt->SetDpi(float(screenDpi),float(screenDpi));auto r=(RECT*)lp;SetWindowPos(w,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);RECT client;GetClientRect(w,&client);winW=dips(client.right);winH=dips(client.bottom);paintLater();return 0;}
 if(m==WM_SIZE){if(wp==SIZE_MINIMIZED||!LOWORD(lp)||!HIWORD(lp))return 0;winW=dips(LOWORD(lp));winH=dips(HIWORD(lp));if(rt)rt->Resize(D2D1::SizeU(LOWORD(lp),HIWORD(lp)));reveal();paintLater();return 0;}
 if(m==WM_GETMINMAXINFO){DefWindowProcW(w,m,wp,lp);auto info=(MINMAXINFO*)lp;info->ptMinTrackSize.x=MulDiv(720,screenDpi,96);info->ptMinTrackSize.y=MulDiv(400,screenDpi,96);return 0;}
 if(m==WM_ERASEBKGND){RECT r;GetClientRect(w,&r);HBRUSH b=CreateSolidBrush(pal.bg);FillRect((HDC)wp,&r,b);DeleteObject(b);return 1;}if(m==WM_PAINT){paint();return 0;}
 if(m==WM_APP+1){std::unique_ptr<Finish> f((Finish*)lp);busy=false;status=L"Listo";if(closingAfterJob)PostMessageW(w,WM_CLOSE,0,0);(*f)();paintLater();return 0;}
 if(m==WM_KEYDOWN||m==WM_SYSKEYDOWN){hideTip();if(m==WM_SYSKEYDOWN&&(wp==VK_SPACE||wp==VK_F4)&&GetKeyState(VK_MENU)<0)return DefWindowProcW(w,m,wp,lp);key(wp);return 0;}
 if(m==WM_CHAR){pressChar(wchar_t(wp));return 0;}
 if(m==WM_CONTEXTMENU){if(busy)return 0;POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};if(p.x==-1){p={100,gridY};}else {ScreenToClient(w,&p);p={dips(p.x),dips(p.y)};}contextX=std::clamp(int(p.x),0,std::max(0,winW-260));contextY=std::clamp(int(p.y),0,std::max(0,winH-int(menus[7].size())*26));menu=7;highlight=-1;paintLater();return 0;}
 int x=dips(GET_X_LPARAM(lp)),y=dips(GET_Y_LPARAM(lp));
 if(m==WM_LBUTTONDOWN){hideTip();if(busy)return 0;SetFocus(w);
 if(menu>=0&&x>=mx()&&x<mx()+260&&y>=my()&&y<my()+int(menus[menu].size())*26){doCmd(menus[menu][(y-my())/26].first);return 0;}
 int old=menu;menu=-1;highlight=-1;if(y<28){int pos=0;for(int i=0;i<7;i++){pos+=headWidth(i);if(x<pos){menu=old==i?-1:i;break;}}}
 else if(old>=0){}else if(y<56){int pos=4;for(auto& a:tools){pos+=toolWidth(a.second);if(x<pos){doCmd(a.first);break;}}}
 else if(y<90){size_t i=x/std::clamp(winW/int(tabs.size()),36,174);if(i<tabs.size()){active=i;halfByte=false;}}
 else if(tab().comparison){}
 else if(inspector&&(leftDock?x<side:x>=winW-side)){if(y>=123&&y<153)doCmd(Endian);}
 else if(y>=94&&x>=(leftDock?winW:winW-side)-12){slide=true;SetCapture(w);scrollToY(y);}
 else if(y>=gridY&&y<winH-26){bool a=false;auto pos=hit(x,y,a);ascii=a;place(pos,GetKeyState(VK_SHIFT)<0);drag=true;SetCapture(w);}
 paintLater();return 0;}
 if(m==WM_LBUTTONDBLCLK&&inspector&&(leftDock?x<side:x>=winW-side)&&!tab().comparison&&y>=157){editInspector(inspectorScroll+size_t((y-157)/20));return 0;}
 if(m==WM_MOUSELEAVE){hideTip();return 0;}
 if(m==WM_MOUSEHOVER){showTip(w);return 0;}
 if(m==WM_MOUSEMOVE){trackTip(w,x,y);if(menu>=0){int i=x>=mx()&&x<mx()+260&&y>=my()?(y-my())/26:-1;if(i>=int(menus[menu].size()))i=-1;if(highlight!=i){highlight=i;paintLater();}}else if(slide)scrollToY(y);else if(drag){bool a;place(hit(x,y,a),true);}return 0;}
 if(m==WM_LBUTTONUP||m==WM_CAPTURECHANGED){drag=slide=false;if(m==WM_LBUTTONUP&&GetCapture()==w)ReleaseCapture();return 0;}
 if(m==WM_MOUSEWHEEL){POINT mouse{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&mouse);mouse.x=dips(mouse.x);
 if(inspector&&!tab().comparison&&(leftDock?mouse.x<side:mouse.x>=winW-side)){inspectorScroll=std::clamp(inspectorScroll-GET_WHEEL_DELTA_WPARAM(wp)/120*3,0,18);paintLater();return 0;}int lines=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*3;auto& top=tab().top;top=lines>=0?(top>=U(lines)?top-lines:0):std::min(maxTop(),top+U(-lines));paintLater();return 0;}
 if(m==WM_CLOSE){if(busy){closingAfterJob=true;stop=true;status=L"Terminando la operación…";paintLater();return 0;}closingAfterJob=false;bool dirty=std::any_of(tabs.begin(),tabs.end(),[](auto& t){return t.doc.state!=t.doc.saved;});if(!dirty||confirm(L"¿Salir y descartar los cambios sin guardar?"))DestroyWindow(w);return 0;}
 if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 }catch(const std::exception& e){status=wide(e.what());paintLater();return 0;}return DefWindowProcW(w,m,wp,lp);}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int showMode){
 int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);bool transfer=argc>1&&std::wstring_view(argv[1])==L"--veta-elevate"&&instance::elevated();
 std::vector<std::wstring> files;std::vector<bool> readOnly;bool ro=false;
 for(int i=transfer?2:1;argv&&i<argc;i++){if(transfer&&std::wstring_view(argv[i])==L"--readonly"){ro=true;continue;}
  std::error_code ec;auto full=std::filesystem::absolute(argv[i],ec);files.push_back(ec?argv[i]:full.wstring());readOnly.push_back(ro);ro=false;}
 if(argv)LocalFree(argv);
 veta::Handle mutex(CreateMutexExW(nullptr,instance::mutexName,0,SYNCHRONIZE|MUTEX_MODIFY_STATE));
 DWORD held=mutex.value?WaitForSingleObject(mutex.value,transfer?15000:0):WAIT_FAILED;
 if(held!=WAIT_OBJECT_0&&held!=WAIT_ABANDONED){
  if(instance::forward(files))return 0;
  MessageBoxW(nullptr,L"La ventana existente no pudo recibir la solicitud.",L"Veta",MB_ICONWARNING);return 5;}
 Settings settings;if(loadConfig(configPath(),settings)){cols=settings.columns;group=settings.grouping;inspector=settings.side;leftDock=settings.left;big=settings.big;backup=settings.backup;pal=settings.colors;themeMode=settings.mode;dark=themeMode!=1;}
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 if(FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,&df))||FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)&dw)))return 2;
 auto font=[&](const wchar_t* face,float size,IDWriteTextFormat** fmt){if(FAILED(dw->CreateTextFormat(face,nullptr,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,size,L"es-MX",fmt)))return false;(*fmt)->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);return true;};
 if(!font(L"Consolas",15,&mono)||!font(L"Segoe UI",14,&sans))return 3;
 WNDCLASSEXW wc{sizeof(WNDCLASSEXW)};wc.style=CS_DBLCLKS;wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);wc.hInstance=h;wc.lpfnWndProc=proc;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);auto icon=[&](int metric){int n=GetSystemMetrics(metric);return (HICON)LoadImageW(h,MAKEINTRESOURCEW(1),IMAGE_ICON,n,n,LR_SHARED);};
 wc.hIcon=icon(SM_CXICON);wc.hIconSm=icon(SM_CXSMICON);wc.lpszClassName=L"Veta.HexEditor";RegisterClassExW(&wc);
 HWND wnd=CreateWindowW(wc.lpszClassName,L"Veta · Editor hexadecimal",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1250,755,nullptr,nullptr,h,nullptr);if(!wnd)return 4;
 SendMessageW(wnd,WM_SETICON,ICON_BIG,(LPARAM)wc.hIcon);SendMessageW(wnd,WM_SETICON,ICON_SMALL,(LPARAM)wc.hIconSm);
 DragAcceptFiles(wnd,TRUE);SetPropW(wnd,instance::marker,(HANDLE)1);
 if(instance::elevated()){SetWindowTextW(wnd,L"Veta · Administrador");ChangeWindowMessageFilterEx(wnd,WM_COPYDATA,MSGFLT_ALLOW,nullptr);ChangeWindowMessageFilterEx(wnd,WM_DROPFILES,MSGFLT_ALLOW,nullptr);ChangeWindowMessageFilterEx(wnd,0x0049,MSGFLT_ALLOW,nullptr);}
 for(size_t i=0;i<files.size();i++){try{Document doc;doc.open(files[i],readOnly[i]);if(i==0)tab().doc=std::move(doc);else newTab(std::move(doc));}catch(const std::exception& e){status=wide(e.what());}}
 if(themeMode==2)SendMessageW(wnd,WM_SETTINGCHANGE,0,0);ShowWindow(wnd,showMode);UpdateWindow(wnd);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}if(brush)brush->Release();if(rt)rt->Release();mono->Release();sans->Release();dw->Release();df->Release();CoUninitialize();return 0;}
