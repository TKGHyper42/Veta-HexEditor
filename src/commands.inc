#include "formats.hpp"
Bytes utf8(const std::wstring& s){int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);Bytes b(n);if(n)WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),(char*)b.data(),n,nullptr,nullptr);return b;}
void newTab(Document d={}){tabs.emplace_back();active=tabs.size()-1;tab().doc=std::move(d);halfByte=false;status=L"Listo";}
void doCmd(int cmd){
 menu=-1;highlight=-1;paintLater();if(busy){status=L"Operación en curso";return;}
 auto& t=tab();auto& d=t.doc;auto s=d.state;std::wstring v;U a=lo(),n=hi()-a;auto portion=n?n:s->size;U origin=n?a:0;
 if(t.comparison && cmd!=NextDiff&&cmd!=PrevDiff&&cmd!=EndCompare&&cmd!=Close&&cmd!=Quit&&cmd!=New&&cmd!=Open&&cmd!=OpenRO&&cmd!=About){status=L"Cierra la comparación para editar";return;}
 switch(cmd){
 case Administrator:{
 if(instance::elevated()){status=L"Modo administrador activo";break;}
 std::wstring args=L"--veta-elevate";
 for(const auto& page:tabs){
  ensure(page.doc.state==page.doc.saved && (!page.doc.path.empty()||!page.doc.state->size),"Guarda los documentos modificados y las instantaneas antes de elevar.");
  if(!page.doc.path.empty()){args+=page.doc.readOnly?L" --readonly ":L" ";args+=L"\""+page.doc.path+L"\"";}
 }
 ensure(args.size()<32000,"Demasiadas rutas para reiniciar.");
 auto exe=configPath().parent_path();wchar_t path[32768];DWORD n=GetModuleFileNameW(nullptr,path,32768);ensure(n&&n<32768,"Ejecutable no identificado.");
 SHELLEXECUTEINFOW launch{sizeof(launch)};launch.hwnd=win;launch.lpVerb=L"runas";launch.lpFile=path;launch.lpParameters=args.c_str();launch.lpDirectory=exe.c_str();launch.nShow=SW_SHOWNORMAL;
 if(ShellExecuteExW(&launch))DestroyWindow(win);else status=GetLastError()==ERROR_CANCELLED?L"Elevación cancelada":L"Windows no pudo iniciar el modo administrador";
 break;}
 case New:newTab();break;
 case Open:case OpenRO:if(pick(L"Abrir archivo",v)){Document other;other.open(v,cmd==OpenRO);newTab(std::move(other));}break;
 case Save:case SaveAs:{v=d.path;if(cmd==SaveAs||v.empty()||d.readOnly)if(!pick(L"Guardar como",v))break;filePath(v);auto target=destination(v);if(target&&!confirm(L"¿Reemplazar el archivo de destino?"))break;
 auto copy=d;bool bak=backup;job([copy,v,bak,target]()mutable->Finish{save(copy,v,bak,target);return [copy=std::move(copy)]()mutable{tab().doc=std::move(copy);tab().label.clear();status=L"Guardado";};});break;}
 case Close:if(s!=d.saved&&!confirm(L"¿Cerrar esta pestaña y descartar los cambios en memoria?"))break;tabs.erase(tabs.begin()+active);if(tabs.empty())tabs.emplace_back();active=std::min(active,tabs.size()-1);halfByte=false;break;
 case Quit:PostMessageW(win,WM_CLOSE,0,0);break;
 case Undo:d.undo();place(t.caret);break;case Redo:d.redo();place(t.caret);break;
 case Copy:copy();break;case Cut:ensure(!d.readOnly,"Solo lectura.");copy();apply(a,n,{});break;
 case Paste:case PasteHex:{auto raw=cmd==Paste?binaryPaste():std::nullopt;Bytes b;if(raw)b=std::move(*raw);else{auto st=pasted();b=(cmd==PasteHex||!ascii)?parseFormat(st,L"hex"):utf8(st);}U remove=n?n:insert?0:std::min<U>(b.size(),s->size-a);apply(a,remove,std::move(b));break;}
 case Delete:if(!n&&a<s->size)n=1;if(n&&confirm(L"¿Eliminar los bytes seleccionados del documento en memoria?"))apply(a,n,{});break;
 case Range:if(ask(L"Seleccionar rango",L"Offset inicial y longitud en hexadecimal, separados por espacio",v)){std::wistringstream in(v);std::wstring x,y;in>>x>>y;U p=num(x),k=num(y);ensure(p<=s->size&&k<=s->size-p,"Rango fuera del archivo.");place(p);place(p+k,true);}break;
 case Fill:ensure(n&&n<=64ull<<20,"Selecciona hasta 64 MiB.");if(ask(L"Rellenar",L"Patrón de bytes en hexadecimal",v)){auto b=pattern(v,false).data;Bytes out((size_t)n);for(size_t i=0;i<out.size();i++)out[i]=b[i%b.size()];apply(a,n,std::move(out));}break;
 case Go:if(ask(L"Ir a offset",L"Offset hexadecimal",v)){U p=num(v);ensure(p<=s->size,"Offset fuera del archivo.");place(p);}break;
 case EditValue:case FindNum:{if(!ask(cmd==EditValue?L"Editar entero":L"Buscar entero",L"Ancho (1/2/3/4/8 bytes) y valor decimal. Se usa el endian del inspector.",v))break;
 std::wistringstream in(v);int width=0;std::wstring val;in>>width>>val;ensure(width==1||width==2||width==3||width==4||width==8,"Ancho no valido.");U u;if(!val.empty()&&val[0]==L'-'){auto sv=std::stoll(val);ensure(width==8||sv>=-(1ll<<(width*8-1)),"Fuera de rango.");u=U(sv);}else{u=num(val,10);ensure(width==8||u<(1ull<<(width*8)),"Fuera de rango.");}Bytes bytes(width);for(int i=0;i<width;i++)bytes[big?width-1-i:i]=u>>(i*8);
 if(cmd==FindNum){lastPattern={bytes,Bytes(bytes.size(),255)};search(false,false);}else{ensure(U(width)<=s->size-t.caret,"Faltan bytes.");apply(t.caret,width,std::move(bytes));}break;}
 case FindHex:case SearchString:if(ask(L"Buscar",cmd==FindHex?L"Patrón hexadecimal. Usa ?? o un nibble ? para comodines.":L"Texto UTF-8",v)){if(cmd==FindHex)lastPattern=pattern(v,true);else{auto bytes=utf8(v);lastPattern={bytes,Bytes(bytes.size(),255)};}search(false,false);}break;
 case Next:case Prev:search(cmd==Prev,true);break;
 case Replace:{ensure(n&&!lastPattern.data.empty()&&n==lastPattern.data.size(),"Selecciona una coincidencia de la busqueda.");auto current=selection();for(size_t i=0;i<current.size();i++)ensure((current[i]&lastPattern.mask[i])==lastPattern.data[i],"La seleccion no coincide.");if(ask(L"Reemplazar",L"Nuevos bytes hexadecimales",v))apply(a,n,pattern(v,false).data);break;}
 case ReplaceEvery:{
 ensure(!d.readOnly,"Documento de solo lectura.");if(!ask(L"Reemplazar todas",L"Patrón hexadecimal de búsqueda (admite ?)",v))break;auto needle=pattern(v,true);v.clear();
 if(!ask(L"Reemplazar todas",L"Nuevos bytes hexadecimales. Vacío elimina las coincidencias.",v))break;Bytes bytes=v.empty()?Bytes{}:pattern(v,false).data;
 if(!confirm(L"¿Reemplazar todas las coincidencias del documento? Puedes deshacer en un paso."))break;
 job([=]()->Finish{auto result=replaceAll(s,needle,bytes,stop);return [=]{if(result.count){auto& doc=tab().doc;doc.undoStack.push_back(doc.state);doc.redoStack.clear();doc.state=result.result;place(0);}status=std::to_wstring(result.count)+L" coincidencias reemplazadas";};});break;}
 case Mark:{auto it=std::find(t.marks.begin(),t.marks.end(),t.caret);if(it==t.marks.end()){t.marks.push_back(t.caret);std::sort(t.marks.begin(),t.marks.end());status=L"Marcador añadido";}else{t.marks.erase(it);status=L"Marcador retirado";}break;}
 case NextMark:if(!t.marks.empty()){auto it=std::upper_bound(t.marks.begin(),t.marks.end(),t.caret);place(it==t.marks.end()?t.marks.front():*it);}break;
 case FloatDock:toggleFloating();break;case Inspector:if(floating)attachInspector(leftDock);inspector=!inspector;break;case Dock:attachInspector(!leftDock);break;case Endian:big=!big;break;
 case Row:case Group:if(ask(L"Distribución",cmd==Row?L"Bytes por fila (4–32)":L"Bytes por grupo (1–16)",v)){auto k=num(v,10);ensure(k>=(cmd==Row?4:1)&&k<=U(cmd==Row?32:16),"Numero fuera del intervalo.");if(cmd==Row)cols=int(k);else group=int(k);reveal();}break;
 case ThemeSettings:case Colors:{
     ui::Theme selected{L"Actual",pal,dark};bool follow=themeMode==2;
     if(!editTheme(win,selected,follow,configPath().parent_path()/L"themes"))break;
     int mode=follow?2:selected.dark?0:1;
     saveConfig(configPath(),Settings{cols,group,mode,inspector,leftDock,big,backup,selected.colors});
     themeMode=mode;pal=selected.colors;dark=selected.dark;title(win);if(floating)title(floating);paintLater();
     status=L"Tema aplicado y guardado";break;}
 case Backup:backup=!backup;status=backup?L"Copias de seguridad activadas":L"Copias de seguridad desactivadas";break;
 case History:{std::wstring log=L"Revisiones recuperables: "+std::to_wstring(d.undoStack.size())+L"\r\n";for(auto& h:d.undoStack)log+=std::to_wstring(h->size)+L" bytes\r\n";show(L"Historial de edición",log);break;}
 case Hashes:case Stats:job([=]()->Finish{auto report=analyze(*s,origin,portion,cmd==Hashes,stop);return [=]{show(cmd==Hashes?L"Checksums y hashes":L"Distribución y entropía",report);};});break;
 case Compare:case Region:if(pick(L"Comparación binaria",v)){Document other;other.open(v,true);U begin=0,b0=0,length=UINT64_MAX;if(cmd==Region){std::wstring r;if(!ask(L"Comparar regiones",L"Inicio A, inicio B y longitud en hexadecimal",r))break;std::wistringstream in(r);std::wstring x,y,z;in>>x>>y>>z;begin=num(x);b0=num(y);length=num(z);ensure(begin<=s->size&&length<=s->size-begin&&b0<=other.state->size&&length<=other.state->size-b0,"Rango no valido.");}
 t.comparison=Comparison{s,other.state,begin,b0,std::min(length,s->size-begin),std::min(length,other.state->size-b0)};t.peerName=std::filesystem::path(v).filename().wstring();t.top=0;t.compareAt=0;diffSeek(false,true);}break;
 case NextDiff:case PrevDiff:diffSeek(cmd==PrevDiff);break;
 case EndCompare:t.comparison.reset();reveal();break;
 case Signature:{Bytes b(size_t(std::min<U>(s->size-a,16)));s->read(a,b.data(),b.size());std::wstring sig=L"Sin coincidencia";for(auto& x:std::vector<std::pair<std::wstring,std::wstring>>{{L"89504E470D0A1A0A",L"PNG"},{L"504B0304",L"ZIP"},{L"4D5A",L"DOS / PE"},{L"7F454C46",L"ELF"},{L"25504446",L"PDF"},{L"FFD8FF",L"JPEG"},{L"1F8B",L"Gzip"},{L"47494638",L"GIF"}}){auto p=pattern(x.first,false);if(b.size()>=p.data.size()&&std::equal(p.data.begin(),p.data.end(),b.begin())){sig=x.second;break;}}status=L"Firma en selección: "+sig;break;}
 case Strings:job([=]()->Finish{auto report=strings(*s,origin,portion,stop);return [report]{show(L"Cadenas · offset inicial · hasta 2000 resultados",report);};});break;
 case Import:case Export:{std::wstring fmt=L"hex";if(!ask(L"Formato",L"hex, base64, ihex, srec, c, cpp, cs, py, rust o java",fmt))break;
 if(!ask(cmd==Import?L"Importar":L"Exportar",cmd==Import?L"Ruta del archivo de representación":L"Ruta de un archivo nuevo",v))break;filePath(v);
 job([=]()->Finish{if(cmd==Import){File in(v);ensure(in.size<=32ull<<20,"Entrada de texto mayor de 32 MiB.");Bytes buf(size_t(in.size));in.read(0,buf.data(),buf.size());std::wstring str(buf.begin(),buf.end());Document result;result.edit(0,0,parseFormat(str,fmt));return [result]{newTab(result);};}
 ensure(portion<=16ull<<20,"Exporta una seleccion de hasta 16 MiB.");Bytes b((size_t)portion);s->read(origin,b.data(),b.size());auto enc=utf8(formatBytes(b,fmt));Document out;out.edit(0,0,std::move(enc));Handle h(CreateFileW(v.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(h.value!=INVALID_HANDLE_VALUE,"Destino existente o inaccesible.");writeTo(*out.state,h.value,0,out.state->size);return []{status=L"Exportación completada";};});break;}
 case Split:{std::wstring z;if(!ask(L"Dividir",L"Tamaño de cada parte en bytes decimales",z)||!ask(L"Dividir",L"Prefijo de ruta para las partes .1, .2, …",v))break;U chunk=num(z,10);ensure(chunk>0&&s->size/chunk<10000,"Tamano de parte no valido.");filePath(v);job([=]()->Finish{for(U off=0,part=1;off<s->size;part++){ensure(!stop,"Cancelado; las partes creadas se conservan.");auto p=v+L"."+std::to_wstring(part);filePath(p);Handle h(CreateFileW(p.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(h.value!=INVALID_HANDLE_VALUE,"Parte existente o inaccesible.");U k=std::min(chunk,s->size-off);writeTo(*s,h.value,off,k);off+=k;}return []{status=L"División completada";};});break;}
 case Join:{std::wstring paths;if(!ask(L"Combinar",L"Rutas de entrada separadas por |, en orden",paths)||!ask(L"Combinar",L"Ruta del archivo nuevo",v))break;filePath(v);job([=]()->Finish{std::wistringstream in(paths);std::wstring p;std::vector<Document> src;while(std::getline(in,p,L'|')){Document f;f.open(p,true);src.push_back(std::move(f));}ensure(!src.empty(),"Falta origen.");Handle h(CreateFileW(v.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(h.value!=INVALID_HANDLE_VALUE,"Destino existente o inaccesible.");for(auto& f:src){ensure(!stop,"Cancelado.");writeTo(*f.state,h.value,0,f.state->size);}return []{status=L"Combinación completada";};});break;}
 case ReadDisk:case ReadProcess:{
 bool disk=cmd==ReadDisk;
 if(!ask(disk?L"Disco físico · solo lectura":L"Memoria de proceso · solo lectura",
        disk?L"Número de disco decimal, offset hexadecimal y longitud hexadecimal (máx. 4 MiB).":L"PID decimal, dirección hexadecimal y longitud hexadecimal (máx. 4 MiB).",v))break;
 std::wistringstream in(v);std::wstring target,address,size,extra;in>>target>>address>>size;ensure(!(in>>extra),"Sobran argumentos.");
 U id=num(target,10),offset=num(address),length=num(size);ensure(id<=UINT32_MAX&&length&&length<=4*1024*1024,"Intervalo fuera de rango.");
 std::shared_ptr<Handle> handle;std::wstring label;
 if(disk)label=L"Disco "+target;
 else{
   DWORD session=0,mine=0;ensure(ProcessIdToSessionId(DWORD(id),&session)&&ProcessIdToSessionId(GetCurrentProcessId(),&mine)&&session==mine&&session!=0,"El proceso debe pertenecer a esta sesion interactiva.");
   handle=std::make_shared<Handle>(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ,FALSE,DWORD(id)));ensure(handle->value,"Windows denego el acceso al proceso.");
   auto owner=[](HANDLE process){HANDLE h=nullptr;ensure(OpenProcessToken(process,TOKEN_QUERY,&h),"No se pudo verificar el usuario.");Handle token(h);DWORD n=0;GetTokenInformation(h,TokenUser,nullptr,0,&n);Bytes buf(n);ensure(n&&GetTokenInformation(h,TokenUser,buf.data(),n,&n),"Usuario inaccesible.");return buf;};
   auto a=owner(GetCurrentProcess()),b=owner(handle->value);ensure(EqualSid(((TOKEN_USER*)a.data())->User.Sid,((TOKEN_USER*)b.data())->User.Sid),"El proceso pertenece a otro usuario.");
   wchar_t path[32768];DWORD n=32768;ensure(QueryFullProcessImageNameW(handle->value,0,path,&n),"Proceso inaccesible.");label=std::filesystem::path(std::wstring(path,n)).filename().wstring()+L" (PID "+target+L")";
 }
 if(!confirm(L"¿Leer "+std::to_wstring(length)+L" bytes de "+label+L" en 0x"+hex(offset,1)+L" como una instantánea?"))break;
 job([=]()->Finish{auto data=disk?diskRange(DWORD(id),offset,size_t(length)):processRange(handle->value,offset,size_t(length));
   Document snapshot;snapshot.edit(0,0,std::move(data));snapshot.saved=snapshot.state;snapshot.undoStack.clear();snapshot.readOnly=true;
   return [snapshot,label,offset]{newTab(snapshot);tab().label=label+L" @"+hex(offset,1);status=L"Instantánea de solo lectura · Guardar como para exportar";};});break;}
 case KeepSettings:if(confirm(L"¿Guardar las preferencias junto al ejecutable?")){saveConfig(configPath(),Settings{cols,group,themeMode,inspector,leftDock,big,backup,pal});status=L"Preferencias guardadas";}break;
 case About:show(L"Veta",L"Veta 0.3.1 · Editor hexadecimal para Windows x64\r\nC++20 · Direct2D · DirectWrite\r\nTeclas: Tab cambia HEX/ASCII. Insert alterna INS/OVR. F10 abre el menú.");break;
 }
 paintLater();
}
