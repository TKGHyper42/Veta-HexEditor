{
 using namespace ui;
 for(auto& t:presets()){
     bool ok=true;for(auto m:colorMembers)ok&=parseRGB(rgbText(t.colors.*m))==t.colors.*m;
     test(ok,"preset RGB round trip");
 }
 for(auto bad:{L"..",L"x/x",L"actual",L"Veta claro",L"x.",L"a:b"})test(!validThemeName(bad),"invalid theme name rejected");
 bool invalid=false;try{parseRGB(L"12XZ78");}catch(...){invalid=true;}test(invalid,"invalid RGB rejected");
 auto dir=root/L"theme-fixtures";auto t=presets()[2];t.name=L"Mi océano";t.colors.sel=RGB(9,10,11);
 writeTheme(dir,t,false);auto entries=userThemes(dir);
 test(entries.size()==1&&entries[0].name==t.name&&entries[0].dark&&entries[0].colors.sel==RGB(9,10,11),"named theme saved and reloaded");
 t.dark=false;t.colors.bg=RGB(11,22,33);writeTheme(dir,t,true);
 auto updated=readTheme(themeFile(dir,t.name));
 test(!updated.dark&&updated.colors.bg==t.colors.bg,"explicit theme update");
 std::ofstream(dir/L"Veta-Dañado.vtheme")<<"VETATHEME1 dark\n001122\n";
 test(userThemes(dir).size()==1,"invalid theme isolated from valid themes");
}
