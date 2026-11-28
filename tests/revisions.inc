{
 std::atomic_bool cancel(false);Document source;
 source.edit(0,0,{0x11,0x12,0x11,0x02});
 auto changed=replaceAll(source.state,pattern(L"1?",true),{7,8},cancel);
 auto unpack=[](Snapshot s){Bytes b(size_t(s->size));s->read(0,b.data(),b.size());return b;};
 test(changed.count==3 && unpack(changed.result)==Bytes({7,8,7,8,7,8,2}),"replace all masked with growth");
 test(unpack(source.state)==Bytes({17,18,17,2}),"replacement preserves undo snapshot");
 test(unpack(replaceAll(source.state,pattern(L"11",true),{},cancel).result)==Bytes({18,2}),"empty replacement");
 Bytes edge((1<<18)+4,0);edge[(1<<18)-1]=1;edge[1<<18]=2;Document cross;cross.edit(0,0,std::move(edge));
 test(replaceAll(cross.state,pattern(L"01 02",true),{3},cancel).count==1,"replacement spanning block");
 cancel=true;bool refused=false;try{replaceAll(source.state,pattern(L"11",true),{},cancel);}catch(...){refused=true;}test(refused,"cancel before publish");cancel=false;
 Document other;other.edit(0,0,{0x11,0x43,0x11,0x51,0x83});Comparison pair{source.state,other.state,0,0,4,5};
 test(pair.seek(0,false,cancel)==1&&pair.seek(2,false,cancel)==3&&pair.seek(2,true,cancel)==1&&pair.seek(4,true,cancel)==4,"parallel comparison directions and tail");
 const std::wstring phrase=L"Niñez Ελληνικά 世界 🌙";Bytes utf;
 for(auto c:phrase){auto b=pack(c,2,false);utf.insert(utf.end(),b.begin(),b.end());}Document unicode;unicode.edit(0,0,utf);
 test(strings(*unicode.state,0,utf.size(),cancel).find(phrase)!=std::wstring::npos,"Unicode accented Greek CJK and surrogate pair");
 for(size_t i=0;i<utf.size();i+=2)std::swap(utf[i],utf[i+1]);Document be;be.edit(0,0,utf);
 test(strings(*be.state,0,utf.size(),cancel).find(phrase)!=std::wstring::npos,"UTF-16BE strings");
 for(bool order:{false,true}){
  for(auto row:Rows{{L"Float16",L"-0.125"},{L"Float32",L"1.5"},{L"Float64",L"-0.25"},{L"Unix UTC",L"2026-11-27 19:15:11"},{L"GUID",L"12345678-90AB-CDEF-1234-ABCD01234567"},{L"SLEB128",L"-4096"},{L"ULEB128",L"18446744073709551615"},{L"UTF-16",L"U+5B57"},{L"Int24",L"-8388608"},{L"UInt64",L"18446744073709551615"}}){
   auto b=inspectorBytes(row.first,row.second,order);Document val;val.edit(0,0,b);auto rows=inspect(*val.state,0,order);
   test(std::find(rows.begin(),rows.end(),row)!=rows.end(),"typed inspector roundtrip");
  }
 }
 auto create=[](const std::wstring& path,const Bytes& bytes){Handle h(CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(h.value!=INVALID_HANDLE_VALUE,"fixture already exists");DWORD n;ensure(WriteFile(h.value,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size(),"fixture write");};
 auto read=[](const std::wstring& path){File f(path);Bytes b(size_t(f.size));f.read(0,b.data(),b.size());return b;};
 auto path=(root/L"atomic.bin").wstring();create(path,{1,2,3});auto original=destination(path);
 auto write=[&](HANDLE h){writeTo(*source.state,h,0,source.state->size);};
 bool failed=false;
 try{publish(path,original,true,[&](HANDLE h){write(h);throw std::runtime_error("simulated write failure");});}catch(...){failed=true;}
 test(failed&&read(path)==Bytes({1,2,3}),"interrupted temporary write preserves original");
 Sleep(2);publish(path,original,true,write);
 test(read(path)==unpack(source.state),"real ReplaceFileW publication");
 bool backupFound=false;for(auto& entry:std::filesystem::directory_iterator(root))if(entry.path().extension()==L".bak"&&read(entry.path().wstring())==Bytes({1,2,3}))backupFound=true;
 test(backupFound,"backup has original bytes");
 auto external=(root/L"external.bin").wstring();auto old=(root/L"prior-original.bin").wstring();create(external,{55});auto expected=destination(path);failed=false;
 Sleep(2);try{publish(path,expected,true,[&](HANDLE h){write(h);ensure(ReplaceFileW(path.c_str(),external.c_str(),old.c_str(),0,nullptr,nullptr),"fixture external change");});}catch(...){failed=true;}
 test(failed&&read(path)==Bytes({55})&&read(old)==unpack(source.state),"external replacement while staging detected");
 auto race=(root/L"new-name.bin").wstring();failed=false;
 try{publish(race,{},false,[&](HANDLE h){write(h);create(race,{99});});}catch(...){failed=true;}
 test(failed&&read(race)==Bytes({99}),"new destination appearing during write preserved");
 Bytes own={11,24,0,56};test(processRange(GetCurrentProcess(),uintptr_t(own.data()),own.size())==own,"process snapshot of owned fixture");
 auto dense=(root/L"dense-64MiB.bin").wstring();Bytes page(1<<20,0x75);{
 Handle h(CreateFileW(dense.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));ensure(h.value!=INVALID_HANDLE_VALUE,"dense fixture");
 for(int i=0;i<64;i++){if(i==63)page.back()=0xab;DWORD n;ensure(WriteFile(h.value,page.data(),DWORD(page.size()),&n,nullptr)&&n==page.size(),"dense fixture write");}ensure(FlushFileBuffers(h.value),"flush dense file");}
 State large;large.file=std::make_shared<File>(dense);large.append(0,large.file->size,nullptr);auto started=std::chrono::steady_clock::now();
 auto found=find(large,pattern(L"75 AB",false),0,false,cancel);auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
 test(found==(64ull<<20)-2,"dense file search through last byte");std::cout<<"dense_bytes="<<large.size<<" dense_search_ms="<<ms<<"\n";
}
