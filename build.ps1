$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$vc = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'
$lines = & $env:ComSpec /d /c ('call "' + $vc + '" x64_x86 >nul && set')
if ($LASTEXITCODE) { throw 'x86 compiler missing' }
foreach ($line in $lines) {
    if ($line -match '^(Path|Include|Lib|LibPath|VCToolsInstallDir|WindowsSdkDir|WindowsSDKVersion|UniversalCRTSdkDir|UCRTVersion)=(.*)$') { [Environment]::SetEnvironmentVariable($Matches[1],$Matches[2],'Process') }
}
cl.exe /nologo /O2 /MT /std:c++17 /EHsc /utf-8 /W4 /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 lastcall.cpp /Fe:LastCall.exe /link /SUBSYSTEM:CONSOLE,6.01
if ($LASTEXITCODE) {throw 'build failed'}
dumpbin.exe /headers LastCall.exe|Select-String 'machine \(|subsystem version'
