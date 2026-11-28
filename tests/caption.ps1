param([Parameter(Mandatory=$true)][string]$Fixture)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class VetaCaptionTest {
 [StructLayout(LayoutKind.Sequential)] public struct Rect {public int left,top,right,bottom;}
 [StructLayout(LayoutKind.Sequential)] public struct Title {
   public int size;public Rect bounds;
   [MarshalAs(UnmanagedType.ByValArray,SizeConst=6)]public uint[] state;
   [MarshalAs(UnmanagedType.ByValArray,SizeConst=6)]public Rect[] parts;
 }
 [DllImport("user32.dll",EntryPoint="SendMessageW")] static extern IntPtr TitleInfo(IntPtr h,uint m,IntPtr wp,ref Title info);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr w);
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
 public static void Caption(IntPtr h,int index,int hit,int command){
   Title t=new Title();t.size=Marshal.SizeOf(typeof(Title));t.state=new uint[6];t.parts=new Rect[6];
   TitleInfo(h,0x33f,IntPtr.Zero,ref t);var r=t.parts[index];
   if(r.right<=r.left||r.bottom<=r.top)throw new Exception("Empty caption button "+index);
   int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
   var pt=(IntPtr)((x&65535)|(y<<16));
   var actual=SendMessageW(h,0x84,IntPtr.Zero,pt).ToInt32();
   if(actual!=hit)throw new Exception("Wrong native hit test "+actual+" expected "+hit);
   PostMessageW(h,0x112,(IntPtr)command,pt);
 }
 [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr h,uint which);
 [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
 [DllImport("user32.dll")] public static extern bool IsZoomed(IntPtr h);
 [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr h);
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int n);
 [DllImport("user32.dll")] public static extern IntPtr SendMessageW(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h,uint m,IntPtr w,IntPtr l);
}
"@
function Wait-State([scriptblock]$Condition){
 for($i=0;$i -lt 100;$i++){if((& $Condition)){return};Start-Sleep -Milliseconds 80}
 throw "Tiempo de espera agotado: $Condition"
}
function Caption([string]$Id){
 switch($Id){
 'Minimize'{[VetaCaptionTest]::Caption($h,2,8,0xF020)}
 'Maximize'{[VetaCaptionTest]::Caption($h,3,9,0xF030)}
 'Restore'{[VetaCaptionTest]::Caption($h,3,9,0xF120)}
 'Close'{[VetaCaptionTest]::Caption($h,5,20,0xF060)}
 }
}
$exe=Get-Item -LiteralPath $Fixture
if($exe.Name -ne 'fixture-ui.exe'){throw 'Use the test executable.'}
$null=[VetaCaptionTest]::SetProcessDPIAware()
$p=Start-Process -FilePath $exe.FullName -WorkingDirectory $exe.DirectoryName -PassThru -WindowStyle Normal
Wait-State {$p.Refresh();$p.MainWindowHandle -ne 0}
$h=$p.MainWindowHandle
$null=[VetaCaptionTest]::ShowWindow($h,9)
$element=[System.Windows.Automation.AutomationElement]::FromHandle($h)
foreach($size in 0,1){if([VetaCaptionTest]::SendMessageW($h,0x7f,[IntPtr]$size,[IntPtr]0) -eq 0){throw 'Missing window icon'}}
Caption 'Minimize';Wait-State {[VetaCaptionTest]::IsIconic($h)}
$null=[VetaCaptionTest]::ShowWindow($h,9);Wait-State {![VetaCaptionTest]::IsIconic($h)}
Caption 'Maximize';Wait-State {[VetaCaptionTest]::IsZoomed($h)}
Caption 'Restore';Wait-State {![VetaCaptionTest]::IsZoomed($h)}
[VetaCaptionTest]::SendMessageW($h,0x102,[IntPtr]65,[IntPtr]0)|Out-Null
[VetaCaptionTest]::SendMessageW($h,0x102,[IntPtr]66,[IntPtr]0)|Out-Null
Caption 'Close';Wait-State {![VetaCaptionTest]::IsWindowEnabled($h)}
function Answer([int]$Answer){
 Wait-State {[VetaCaptionTest]::GetWindow($h,6) -ne $h -and [VetaCaptionTest]::GetWindow($h,6) -ne 0}
 $dialog=[VetaCaptionTest]::GetWindow($h,6)
 [VetaCaptionTest]::PostMessageW($dialog,0x111,[IntPtr]$Answer,[IntPtr]0)|Out-Null
}
Answer 2;Wait-State {[VetaCaptionTest]::IsWindowEnabled($h)}
Caption 'Close';Wait-State {![VetaCaptionTest]::IsWindowEnabled($h)}
Answer 1;Wait-State {$p.HasExited}
'PASS native minimize, maximize, restore, close, cancel and confirm; both window icon sizes.'

# Start a long checksum of the synthetic sparse file and close once.
$sparse=Join-Path $exe.DirectoryName 'sparse-test.img'
if(Test-Path -LiteralPath $sparse){
 $p=Start-Process -FilePath $exe.FullName -ArgumentList ('"'+$sparse+'"') -WorkingDirectory $exe.DirectoryName -PassThru -WindowStyle Normal
 Wait-State {$p.Refresh();$p.MainWindowHandle -ne 0}
 $h=$p.MainWindowHandle;$null=[VetaCaptionTest]::ShowWindow($h,9);Start-Sleep -Milliseconds 250
 function Click-Client([int]$x,[int]$y){
  $pos=[IntPtr](($y -shl 16) -bor $x)
  [VetaCaptionTest]::SendMessageW($h,0x201,[IntPtr]1,$pos)|Out-Null
  [VetaCaptionTest]::SendMessageW($h,0x202,[IntPtr]0,$pos)|Out-Null
 }
 Click-Client 290 12
 Click-Client 290 116
 Start-Sleep -Milliseconds 250
 Caption 'Close';Wait-State {$p.HasExited}
 'PASS single close during sparse-file analysis.'
}
