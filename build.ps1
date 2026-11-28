param([switch]$Tests,[switch]$GuiFixture,[string]$ToolchainBin)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$tag=(Get-Date -Format 'yyyyMMdd-HHmmssfff')+'-'+[guid]::NewGuid().ToString('N').Substring(0,6)
$out=Join-Path $root "build\$tag"
[IO.Directory]::CreateDirectory($out)|Out-Null
$env:TMP=$out
$env:TEMP=$out
$env:TMPDIR=$out
$bin=$ToolchainBin
if(-not $bin){$bin=$env:VETA_TOOLCHAIN_BIN}
if(-not $bin){$bin='C:\msys64\ucrt64\bin'}
if(-not (Test-Path -LiteralPath (Join-Path $bin 'g++.exe'))){throw 'Specify the installed UCRT64 toolchain with -ToolchainBin.'}
$env:PATH="$bin;$env:PATH"
Push-Location -LiteralPath $out
try{
 if(-not [IO.File]::Exists((Join-Path $root 'assets\veta-window.ico'))){& python -B -I (Join-Path $root 'assets\make_icon.py');if($LASTEXITCODE){throw 'icon'}}
 & "$bin\windres.exe" --include-dir (Join-Path $root assets) (Join-Path $root 'assets\veta.rc') -o veta-res.o
 if($LASTEXITCODE){throw 'windres'}
 $argsC=@('-std=c++20','-O2','-DNDEBUG','-DUNICODE','-D_UNICODE','-static','-static-libgcc','-static-libstdc++','-finput-charset=UTF-8','-fexec-charset=UTF-8','-save-temps=obj')
 & "$bin\g++.exe" @argsC -municode -mwindows (Join-Path $root 'src\app.cpp') veta-res.o -o Veta.exe -ld2d1 -ldwrite -luuid -ldwmapi -luxtheme -lbcrypt -lcrypt32 -lole32 -lshell32 -lgdi32 -lwbemuuid -loleaut32 -ladvapi32
 if($LASTEXITCODE){throw 'g++ GUI'}
 if($GuiFixture){
 & "$bin\g++.exe" @argsC -municode -mwindows (Join-Path $root 'tests\gui_fixture.cpp') veta-res.o -o fixture-ui.exe -ld2d1 -ldwrite -luuid -ldwmapi -luxtheme -lbcrypt -lcrypt32 -lole32 -lshell32 -lgdi32 -lwbemuuid -loleaut32 -ladvapi32
 if($LASTEXITCODE){throw "GUI fixture"}
 }
 if($Tests){
 & "$bin\g++.exe" @argsC (Join-Path $root 'tests\core.cpp') -o core-tests.exe -lbcrypt -lcrypt32 -lpsapi -lwbemuuid -lole32 -loleaut32 -ladvapi32
 if($LASTEXITCODE){throw 'g++ tests'}
 & .\core-tests.exe
 if($LASTEXITCODE){throw 'core tests'}
 }
 Write-Output (Join-Path $out 'Veta.exe')
}finally{Pop-Location}
