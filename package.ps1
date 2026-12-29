param([string]$Compiler="$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe")
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
if(!(Test-Path $Compiler)){ $Compiler=(Get-Command ISCC.exe).Source }
& .\Source\build.cmd
if($LASTEXITCODE){throw 'Build or tests failed'}
& .\installer\art.ps1
New-Item -ItemType Directory -Force dist | Out-Null
& $Compiler /Q installer\ortho.iss
if($LASTEXITCODE){throw 'Installer compile failed'}
$exe='ORTHO-Beta-Setup-x64.exe'
$zip='ORTHO-Beta-Windows-x64.zip'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive=[IO.Compression.ZipFile]::Open("$PSScriptRoot\dist\$zip.tmp",[IO.Compression.ZipArchiveMode]::Create)
try {
 foreach($item in @(
  @("dist\$exe",$exe),
  @('Source\ORTHO.exe','Portable/ORTHO.exe'),
  @('Source\ORTHO.ico','Portable/ORTHO.ico'),
  @('LOOKS.md','Portable/LOOKS.md'),
  @('CALIBRATION.md','Portable/CALIBRATION.md'),
  @('installer\Start here.txt','Start here.txt')
  )){
  [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Resolve-Path $item[0]).Path,$item[1]) | Out-Null
 }
}finally{$archive.Dispose()}
Move-Item -LiteralPath "dist\$zip.tmp" -Destination "dist\$zip" -Force
@($exe,$zip) | ForEach-Object { (Get-FileHash "dist\$_").Hash.ToLowerInvariant()+'  '+$_ } | Set-Content dist\SHA256SUMS.txt -Encoding ascii
