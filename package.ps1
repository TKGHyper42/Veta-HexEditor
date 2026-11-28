param([Parameter(Mandatory=$true)][string]$Executable)
$ErrorActionPreference='Stop'
$exe=Get-Item -LiteralPath $Executable
$version=$exe.VersionInfo.ProductVersion
if($exe.Name -ne 'Veta.exe' -or $version -notmatch '^\d+\.\d+\.\d+$'){throw 'Selecciona una Release de Veta con versión.'}
$release=Join-Path $PSScriptRoot 'release'
$tag='Veta-'+$version+'-windows-x64'
$directory=Join-Path $release $tag
$zip=Join-Path $release ($tag+'.zip')
if((Test-Path -LiteralPath $directory) -or (Test-Path -LiteralPath $zip)){throw 'El destino de esta versión ya existe.'}
[IO.Directory]::CreateDirectory($directory)|Out-Null
Copy-Item -LiteralPath $exe.FullName -Destination (Join-Path $directory 'Veta.exe') -ErrorAction Stop
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'QUICKSTART.md') -Destination $directory
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'third-party') -Destination $directory -Recurse
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($directory,$zip)
$digest=(Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash.ToLowerInvariant()
[IO.File]::WriteAllText($zip+'.sha256',"$digest  $tag.zip"+[Environment]::NewLine,[Text.Encoding]::ASCII)
Write-Output $zip
