#include "read_sources.hpp"
#include "revisions.hpp"
#include "clipboard.hpp"
#include "instance.hpp"
#include "inspector_edit.hpp"
#include "dialogs.hpp"
#include "preferences.hpp"
#include "theme_window.hpp"
int themeMode=0;
#include <d2d1.h>
#include <dwrite.h>
#include <windowsx.h>
#include <process.h>
#include <thread>
#include <functional>
#include <fstream>
#include <filesystem>
#include <map>
using namespace veta;
using namespace ui;
HWND win;ID2D1Factory* df=nullptr;IDWriteFactory* dw=nullptr;ID2D1HwndRenderTarget* rt=nullptr;ID2D1SolidColorBrush* brush=nullptr;IDWriteTextFormat *mono=nullptr,*sans=nullptr;
struct Tab{std::optional<Comparison> comparison;std::wstring peerName,label;U compareAt=0;Document doc;U caret=0,anchor=0,top=0;std::vector<U> marks;};
std::vector<Tab> tabs(1);size_t active=0;Tab& tab(){return tabs.at(active);}
int cols=16,group=4,menu=-1,highlight=-1,contextX=0,contextY=0,winW=900,winH=650;bool inspector=true,leftDock=false,ascii=false,insert=false,big=false,backup=false,drag=false,slide=false,halfByte=false,busy=false,dialogBusy=false;unsigned high=0;
UINT screenDpi=96;
int dips(int pixels){return MulDiv(pixels,96,screenDpi);}
float cell=10,step=20,left=0,gridX=0,txtX=0,side=0;const int gridY=122;std::wstring status=L"Listo";std::atomic_bool stop(false);enum Cmd{New=1,Open,OpenRO,Save,SaveAs,Close,Undo,Redo,Cut,Copy,Paste,PasteHex,Fill,Delete,Range,Go,FindHex,SearchString,FindNum,Next,Prev,Replace,Compare,Region,Stats,Hashes,Strings,Signature,Inspector,Endian,Row,Group,ThemeSettings,Colors,Backup,Mark,NextMark,History,Dock,About,Import,Export,Split,Join,Quit,EditValue,KeepSettings,ReplaceEvery,NextDiff,PrevDiff,EndCompare,FloatDock,ReadDisk,ReadProcess,Administrator};
using Item=std::pair<int,std::wstring>;
std::vector<std::wstring> heads={L"Archivo",L"Edición",L"Buscar",L"Ver",L"Análisis",L"Herramientas",L"Ayuda"};
std::vector<std::vector<Item>> menus={
 {{New,L"Nuevo    Ctrl+N"},{Open,L"Abrir…    Ctrl+O"},{OpenRO,L"Abrir sólo lectura…"},{Save,L"Guardar    Ctrl+S"},{SaveAs,L"Guardar como…"},{Import,L"Importar representación…"},{Export,L"Exportar representación…"},{Close,L"Cerrar pestaña    Ctrl+W"},{Quit,L"Salir"}},
 {{Undo,L"Deshacer    Ctrl+Z"},{Redo,L"Rehacer    Ctrl+Y"},{Cut,L"Cortar    Ctrl+X"},{Copy,L"Copiar    Ctrl+C"},{Paste,L"Pegar    Ctrl+V"},{PasteHex,L"Pegar hexadecimal"},{Range,L"Seleccionar rango…"},{Fill,L"Rellenar bloque…"},{Delete,L"Eliminar selección"},{EditValue,L"Editar valor numérico…"}},
 {{FindHex,L"Buscar hex / comodines…    Ctrl+F"},{SearchString,L"Buscar texto UTF-8…"},{FindNum,L"Buscar entero…"},{Next,L"Siguiente    F3"},{Prev,L"Anterior    Mayús+F3"},{Replace,L"Reemplazar coincidencia…"},{Go,L"Ir a offset…    Ctrl+G"},{Mark,L"Alternar marcador    Ctrl+B"},{NextMark,L"Siguiente marcador"},{ReplaceEvery,L"Reemplazar todas…    Ctrl+H"}},
 {{Inspector,L"Mostrar inspector"},{Dock,L"Cambiar lado del inspector"},{Endian,L"Alternar orden de bytes"},{Row,L"Bytes por fila…"},{Group,L"Agrupación…"},{ThemeSettings,L"Temas de interfaz…"},{Colors,L"Editar paleta…"},{History,L"Historial"},{KeepSettings,L"Guardar preferencias"},{FloatDock,L"Inspector flotante / acoplado"}},
 {{Compare,L"Comparar con archivo…"},{Region,L"Comparar regiones…"},{Stats,L"Distribución y entropía"},{Hashes,L"Checksums y hashes"},{Strings,L"Extraer cadenas"},{Signature,L"Identificar firma"},{NextDiff,L"Diferencia siguiente    F7"},{PrevDiff,L"Diferencia anterior    Mayús+F7"},{EndCompare,L"Cerrar comparación"}},
 {{Split,L"Dividir archivo…"},{Join,L"Combinar archivos…"},{Backup,L"Copias de seguridad al guardar"},{ReadDisk,L"Leer región de disco físico…"},{ReadProcess,L"Leer región de proceso…"},{Administrator,L"Modo administrador…"}},{{About,L"Acerca de Veta"}} ,
 {{Copy,L"Copiar"},{PasteHex,L"Pegar hexadecimal"},{Fill,L"Rellenar bloque…"},{Go,L"Ir a…"},{Mark,L"Alternar marcador"},{EditValue,L"Editar valor…"}}};
std::vector<Item> tools={{New,L"Nuevo"},{Open,L"Abrir"},{Save,L"Guardar"},{Undo,L"↶"},{Redo,L"↷"},{FindHex,L"Buscar"},{Go,L"Ir a"},{Hashes,L"Hash"}};
int headWidth(int i){return int(heads[i].size())*8+22;}int toolWidth(const std::wstring& x){return int(x.size())*8+22;}
extern HWND floating;extern int inspectorScroll;
void paintLater(){InvalidateRect(win,nullptr,FALSE);if(floating)InvalidateRect(floating,nullptr,FALSE);}
U lo(){return std::min(tab().anchor,tab().caret);}U hi(){return std::max(tab().anchor,tab().caret);}
int visible(){return std::max(1,(winH-gridY-29)/int(step));}
U maxTop(){U rows=(tab().comparison?tab().comparison->size():tab().doc.state->size)/(tab().comparison?8:cols)+1;return rows>U(visible())?rows-visible():0;}
void reveal(){auto& t=tab();U r=t.caret/cols;if(r<t.top)t.top=r;if(r>=t.top+visible())t.top=r-visible()+1;t.top=std::min(t.top,maxTop());}
void place(U pos,bool shift=false){auto& t=tab();t.caret=std::min(pos,t.doc.state->size);if(!shift)t.anchor=t.caret;halfByte=false;reveal();paintLater();}
std::wstring name(const Tab& t){return (!t.label.empty()?t.label:t.doc.path.empty()?std::wstring(L"Sin título"):std::filesystem::path(t.doc.path).filename().wstring())+(t.doc.state!=t.doc.saved?L" *":L"")+(t.doc.readOnly?L" [R]":L"");}
void ink(COLORREF c){brush->SetColor(D2D1::ColorF(GetRValue(c)/255.f,GetGValue(c)/255.f,GetBValue(c)/255.f));}
void box(float x,float y,float w,float h,COLORREF c){if(w<=0||h<=0)return;ink(c);rt->FillRectangle(D2D1::RectF(x,y,x+w,y+h),brush);}
struct LabelCache {
 using Key=std::tuple<std::wstring,int,int,bool>;
 std::map<Key,IDWriteTextLayout*> labels;
 ~LabelCache(){clear();}
 void clear(){for(auto& [key,layout]:labels)layout->Release();labels.clear();}
 IDWriteTextLayout* get(const std::wstring& s,float width,float height,bool fixed){
   Key key{s,int(std::ceil(width)),int(std::ceil(height)),fixed};
   auto hit=labels.find(key);if(hit!=labels.end())return hit->second;
   IDWriteTextLayout* layout=nullptr;if(FAILED(dw->CreateTextLayout(s.data(),UINT32(s.size()),fixed?mono:sans,width,height,&layout)))return nullptr;
   if(labels.size()>=768)clear();labels.emplace(std::move(key),layout);return layout;
 }
} labelCache;
void text(float x,float y,float width,const std::wstring& s,COLORREF col,bool fixed=false,float height=22){
 if(width<=0||s.empty())return;auto layout=labelCache.get(s,width,height,fixed);if(!layout)return;
 ink(col);rt->DrawTextLayout(D2D1::Point2F(x,y),layout,brush,D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
struct RowText {
 std::map<std::wstring,IDWriteTextLayout*> cache;
 float advance=0;
 ~RowText(){clear();}
 void clear(){for(auto& item:cache)item.second->Release();cache.clear();}
 IDWriteTextLayout* layout(const std::wstring& s){
   auto it=cache.find(s);if(it!=cache.end())return it->second;
   IDWriteTextLayout* result=nullptr;
   if(FAILED(dw->CreateTextLayout(s.c_str(),UINT32(s.size()),mono,2400,24,&result)))return nullptr;
   if(cache.size()>=1024)clear();cache.emplace(s,result);return result;
 }
 void draw(float x,float y,float spacing,const std::wstring& s,COLORREF color){
   if(s.empty())return;
   if(!advance){DWRITE_TEXT_METRICS m{};auto l=layout(L"0");if(!l||FAILED(l->GetMetrics(&m)))return;advance=m.widthIncludingTrailingWhitespace;}
   auto l=layout(s);if(!l)return;
   rt->SetTransform(D2D1::Matrix3x2F(spacing/advance,0,0,1,x,y));ink(color);
   rt->DrawTextLayout(D2D1::Point2F(),l,brush);rt->SetTransform(D2D1::Matrix3x2F::Identity());
 }
} rowsText;
float hexPos(int i){return gridX+cell*(3*i+(group?i/group:0));}
void bounds(){side=inspector?std::clamp(float(winW)*.27f,205.f,305.f):0;left=inspector&&leftDock?side:0;
 float avail=std::max(100.f,float(winW)-side-20);cell=std::min(10.f,avail/(19+cols*4+(cols-1)/group+3));gridX=left+18*cell;txtX=hexPos(cols)+cell;}
int mx(){if(menu==7)return contextX;int x=0;for(int i=0;i<menu;i++)x+=headWidth(i);return std::min(x,std::max(0,winW-260));}
int my(){return menu==7?contextY:28;}
void paint(){PAINTSTRUCT ps;BeginPaint(win,&ps);if(!rt){RECT r;GetClientRect(win,&r);if(FAILED(df->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),D2D1::HwndRenderTargetProperties(win,D2D1::SizeU(r.right,r.bottom),D2D1_PRESENT_OPTIONS_IMMEDIATELY),&rt))){EndPaint(win,&ps);return;}rt->SetDpi(float(screenDpi),float(screenDpi));rt->CreateSolidColorBrush(D2D1::ColorF(0,0,0),&brush);}
 rt->BeginDraw();box(0,0,winW,winH,pal.bg);bounds();auto& t=tab();auto s=t.doc.state;
 box(0,0,winW,56,pal.bar);int x=0;for(int i=0;i<int(heads.size());i++){int width=headWidth(i);if(menu==i)box(x,0,width,28,pal.sel);text(x+8,4,width-8,heads[i],pal.fg);x+=width;}
 x=4;for(auto& a:tools){int w=toolWidth(a.second);text(x+7,32,w-6,a.second,pal.fg);x+=w;}
 box(0,57,winW,33,pal.panel);int tabW=std::clamp(winW/int(tabs.size()),36,174);
 for(int i=0;i<int(tabs.size());i++){int tx=i*tabW;if(size_t(i)==active){box(tx,57,tabW-1,33,pal.bar);box(tx,87,tabW-1,3,pal.accent);}text(tx+9,63,tabW-15,name(tabs[i]),pal.fg);}
 if(t.comparison){
 const auto& c=*t.comparison;const float half=(winW-16)*.5f, col=(half-150)/8;
 for(int lane=0;lane<2;lane++)text(8+lane*half,97,half-10,lane?t.peerName:name(t),pal.gold);
 for(int row=0;row<=visible();row++){
   U pos=(t.top+row)*8;if(pos>=c.size())break;float y=gridY+row*step;
   unsigned char a[8]{},b[8]{};size_t na=pos<c.spanA?std::min<U>(8,c.spanA-pos):0,nb=pos<c.spanB?std::min<U>(8,c.spanB-pos):0;
   if(na)c.a->read(c.a0+pos,a,na);if(nb)c.b->read(c.b0+pos,b,nb);
   for(int lane=0;lane<2;lane++){float x=8+lane*half;text(x,y,145,hex((lane?c.b0:c.a0)+pos,16),pal.muted,true);
     for(int k=0;k<int(std::max(na,nb));k++){float xx=x+145+col*k;bool differs=k>=int(na)||k>=int(nb)||a[k]!=b[k];
       if(differs)box(xx,y,col-1,step,pal.sel);if(pos+k==t.compareAt)box(xx,y+step-2,col-1,2,pal.gold);
       text(xx+2,y,col,(lane?k<int(nb):k<int(na))?hex(lane?b[k]:a[k]):L"—",pal.fg,true);}
   }
 }
 }else{
 text(left+8,97,17*cell,L"Offset (hex)",pal.gold);for(int i=0;i<cols;i++)rowsText.draw(hexPos(i),97,cell,hex(i),pal.muted);text(txtX,97,90,L"Texto",pal.muted);
 U first=t.top*cols;size_t size=size_t(std::min<U>(s->size>=first?s->size-first:0,U(visible()+1)*cols));Bytes data(size);if(size)s->read(first,data.data(),size);
 std::vector<bool> modified(size);size_t cur=0;s->visit(std::min(first,s->size),size,[&](const Piece& p,U,U n){if(p.bytes)std::fill(modified.begin()+cur,modified.begin()+cur+n,true);cur+=n;});
 for(int row=0;row<visible()+1;row++){U at=first+U(row)*cols;if(at>s->size)break;float y=gridY+row*step;rowsText.draw(left+8,y,cell,hex(at,16),pal.gold);
  std::wstring hexRow,asciiRow;hexRow.reserve(cols*4);asciiRow.reserve(cols);
  for(int i=0;i<cols;i++){size_t k=size_t(row)*cols+i;U offset=at+i;if(k>=data.size())break;
    if(offset>=lo()&&offset<hi()){box(hexPos(i),y,cell*2+1,step,pal.sel);box(txtX+i*cell,y,cell,step,pal.sel);}
    auto v=data[k];if(i&&i%group==0)hexRow+=L' ';hexRow+=hex(v);hexRow+=L' ';asciiRow+=v>=32&&v<127?wchar_t(v):L'·';
  }
  rowsText.draw(gridX,y,cell,hexRow,pal.fg);rowsText.draw(txtX,y,cell,asciiRow,pal.fg);
  for(int i=0;i<cols;i++){size_t k=size_t(row)*cols+i;if(k>=data.size())break;
    if(modified[k]){rowsText.draw(hexPos(i),y,cell,hex(data[k]),pal.gold);rowsText.draw(txtX+i*cell,y,cell,std::wstring(1,asciiRow[i]),pal.gold);}
  }
  if(t.caret>=at&&t.caret-at<U(cols)){
    int i=int(t.caret-at);box(ascii?txtX+i*cell:hexPos(i),y+step-3,ascii?cell:cell*2,2,pal.gold);
    if(halfByte)text(hexPos(i),y,3*cell,hex(high,1)+L"_",pal.gold,true);
  }
 }
 float edge=leftDock?winW-12:winW-side-12;box(edge,94,11,winH-122,pal.panel);
 float track=std::max(20.f,float(winH-124)),thumb=std::max(16.f,float(track*double(visible())/(visible()+double(maxTop()))));
 box(edge+2,94+float(maxTop()?double(t.top)/maxTop():0)*(track-thumb),7,thumb,pal.edge);
 if(inspector){float sx=leftDock?0:winW-side;box(sx,91,side,winH-117,pal.panel);box(sx,91,1,winH-117,pal.edge);text(sx+12,101,side-20,L"Inspector de datos",pal.fg);text(sx+12,127,side-20,big?L"Big-endian ▾":L"Little-endian ▾",pal.gold);
  int j=0;for(auto& [field,value]:inspect(*s,t.caret,big)){int line=j++;if(line<inspectorScroll)continue;float y=157+20*(line-inspectorScroll);if(y>winH-45)break;text(sx+12,y,85,field,pal.muted);text(sx+96,y,side-100,value,pal.fg);}}
 }
 box(0,winH-26,winW,26,pal.bar);text(10,winH-23,winW-14,L"0x"+hex(t.caret,1)+L"    Selección "+std::to_wstring(hi()-lo())+L" B    "+std::to_wstring(s->size)+L" B    "+(insert?L"INS":L"OVR")+L"    "+status,pal.fg);
 if(menu>=0){int px=mx(),py=my();auto& items=menus[menu];box(px,py,260,items.size()*26+2,pal.edge);box(px+1,py+1,258,items.size()*26,pal.panel);for(int i=0;i<int(items.size());i++){if(i==highlight)box(px+2,py+i*26+1,256,26,pal.sel);text(px+10,py+i*26+4,248,items[i].second,pal.fg);}}
 if(rt->EndDraw()==D2DERR_RECREATE_TARGET){brush->Release();brush=nullptr;rt->Release();rt=nullptr;}EndPaint(win,&ps);
}
bool ask(const std::wstring& title,const std::wstring& line,std::wstring& value){dialogBusy=true;bool ok=dialog(win,title,line,value);dialogBusy=false;return ok;}
bool confirm(const std::wstring& line){std::wstring empty;return dialog(win,L"Confirmación",line,empty,false);}
bool closingAfterJob=false;
void show(const std::wstring& title,std::wstring value){if(closingAfterJob)return;dialog(win,title,L"Resultado",value,true,true);}
std::wstring wide(const char* s){std::wstring w;while(*s)w+=wchar_t((unsigned char)*s++);return w;}
U num(const std::wstring& s,int base=16){ensure(!s.empty()&&s[0]!=L'-',"Numero no valido.");size_t n=0;auto value=std::stoull(s,&n,base);ensure(n==s.size(),"Numero no valido.");return value;}
void apply(U a,U n,Bytes bytes){U after=a+bytes.size();tab().doc.edit(a,n,std::move(bytes));place(after);}
Bytes selection(){U n=hi()-lo();ensure(n>0 && n<=16*1024*1024,"Selecciona entre 1 byte y 16 MiB.");Bytes b((size_t)n);tab().doc.state->read(lo(),b.data(),b.size());return b;}
void copy(){auto b=selection();std::wstring v;for(auto byte:b){if(ascii)v+=wchar_t(byte);else{if(!v.empty())v+=L' ';v+=hex(byte);}}
 auto id=RegisterClipboardFormatW(L"Veta.Binary.v1");ensure(id,"No se pudo registrar el formato binario.");
 auto binary=asClipboardBinary(b);auto plain=asClipboardText(v);
 ensure(OpenClipboard(win),"Portapapeles ocupado.");struct CloseCB{~CloseCB(){CloseClipboard();}} guard;
 ensure(EmptyClipboard(),"El portapapeles esta ocupado.");binary.publish(id);plain.publish(CF_UNICODETEXT);
}
std::optional<Bytes> binaryPaste(){
 auto id=RegisterClipboardFormatW(L"Veta.Binary.v1");if(!id||!IsClipboardFormatAvailable(id))return {};
 ensure(OpenClipboard(win),"Portapapeles ocupado.");struct End{~End(){CloseClipboard();}} end;
 return readClipboardBinary(GetClipboardData(id));
}
std::wstring pasted(){
 ensure(OpenClipboard(win),"Portapapeles ocupado.");struct End{~End(){CloseClipboard();}} end;
 auto h=GetClipboardData(CF_UNICODETEXT);ensure(h,"El portapapeles no contiene texto.");return readClipboardText(h);
}
using Finish=std::function<void()>;
void job(std::function<Finish()> work){ensure(!busy,"Hay una operacion en curso.");busy=true;stop=false;status=L"Procesando… Esc para cancelar";paintLater();std::thread([work]{Finish f;try{f=work();}catch(const std::exception& e){auto msg=wide(e.what());f=[msg]{status=msg;};}PostMessageW(win,WM_APP+1,0,(LPARAM)new Finish(std::move(f)));}).detach();}
Pattern lastPattern;
void search(bool back,bool repeat){ensure(!lastPattern.data.empty(),"Primero elige una busqueda.");auto s=tab().doc.state;U start=back?lo():repeat?hi():lo();if(back && !start){status=L"Inicio del archivo";return;}auto p=lastPattern;
 job([=]()->Finish{auto found=find(*s,p,back?start-1:start,back,stop);return [=]{if(found){place(*found);place(*found+p.data.size(),true);status=L"Coincidencia en 0x"+hex(*found,1);}else status=stop?L"Cancelado":L"Sin coincidencias";};});}
void diffSeek(bool back,bool first=false){
 auto c=tab().comparison;ensure(bool(c),"Abre una comparacion.");U pos=tab().compareAt;
 if(!first&&((back&&pos==0)||(!back&&pos+1>=c->size()))){status=L"Fin de las diferencias";return;}
 U start=first?0:back?pos-1:pos+1;
 job([=]()->Finish{auto found=c->seek(start,back,stop);return [=]{if(found){tab().compareAt=*found;tab().top=std::min(maxTop(),*found/8);status=L"Diferencia en A 0x"+hex(c->a0+*found,1)+L" · B 0x"+hex(c->b0+*found,1);}else status=stop?L"Cancelado":L"Sin más diferencias";};});
}
bool pick(const wchar_t* caption,std::wstring& value){return dialog(win,caption,L"Selecciona una unidad y abre las carpetas con doble clic, o escribe la ruta.",value,true,false,true);}
void editInspector(size_t index){
 auto& t=tab();ensure(!t.doc.readOnly,"Documento de solo lectura.");auto fields=inspect(*t.doc.state,t.caret,big);if(index>=fields.size())return;
 auto [type,value]=fields[index];if(!ask(L"Editar "+type,L"Nuevo valor · "+type,value))return;
 auto bytes=inspectorBytes(type,value,big);size_t n=bytes.size();
 if(type==L"ULEB128"||type==L"SLEB128"){unsigned char b[10];auto avail=size_t(std::min<U>(10,t.doc.state->size-t.caret));t.doc.state->read(t.caret,b,avail);n=0;do{++n;}while(n<avail&&(b[n-1]&128));}
 auto pos=t.caret;t.doc.edit(pos,n,std::move(bytes));place(pos);
}
#include "floating.inc"
#include "commands.inc"
#include "tooltips.inc"
#include "window.inc"
