# Richiede PowerShell 7, Python 3.12 e Visual Studio con MSVC x64 e SDK 26100.
# Produce un pacchetto di sviluppo. Non firma e non installa il driver.
param([switch]$Temporary)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$base = (New-Item -ItemType Directory -Force (Join-Path $PSScriptRoot '..\build\mic')).FullName
$outDir = if ($Temporary) { 'temporary-unsigned' } else { 'unsigned' }
$stage = (New-Item -ItemType Directory -Force "$base\$outDir").FullName
$version = '10.0.26100.0'
$rev = 'bc620750290b6bd463a8168ade5e54255ab9cac7'
$wdk = "$base\wdk\c"
$src = "$base\Source"

function Get-VerifiedArchive($url, $name, $digest) {
    $file = "$base\$name"
    if (!(Test-Path -LiteralPath $file)) {
        Invoke-WebRequest -Uri $url -OutFile $file -MaximumRetryCount 2
    }
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $digest) {
        throw "Archivio non corrispondente alla revisione fissata: $name"
    }
}

function Invoke-DriverTool([string]$exe, [string[]]$arguments) {
    $lines = & $exe @arguments 2>&1
    $code = $LASTEXITCODE
    $lines | ForEach-Object { Write-Host $_ }
    if ($code -ne 0) {
        $messages = @($lines | Where-Object { $_ -match 'error|fatal|failure|invalid|missing|failed' })
        if (!$messages.Count) { $messages = $lines }
        $messages | Select-Object -Unique -First 8 | ForEach-Object { Write-Host "::error::$_" }
        throw "Errore $code da $exe"
    }
}

Get-VerifiedArchive "https://codeload.github.com/microsoft/Windows-driver-samples/tar.gz/$rev" 'sample.tar.gz' '95D6B8D56060FF54385CAAAAB088C4593887C47B2B113D4FE4F4D4580A1326A8'
Get-VerifiedArchive 'https://api.nuget.org/v3-flatcontainer/microsoft.windows.wdk.x64/10.0.26100.6584/microsoft.windows.wdk.x64.10.0.26100.6584.nupkg' 'wdk.zip' 'C393D03DFB640B5C92F546B32F6770EF68CD3AAF691956E7D66D8E2C28A1B55E'
New-Item -ItemType Directory -Force "$base\wdk" | Out-Null
Invoke-DriverTool tar @('-xf', "$base\wdk.zip", '-C', "$base\wdk")
Invoke-DriverTool tar @('-xf', "$base\sample.tar.gz", '-C', $base, '--strip-components', '3', "Windows-driver-samples-$rev/audio/simpleaudiosample/Source")
Invoke-DriverTool tar @('-xf', "$base\sample.tar.gz", '-C', $base, '--strip-components', '1', "Windows-driver-samples-$rev/LICENSE")
$prepare = @("$PSScriptRoot\prepare.py", $src)
if ($Temporary) { $prepare += '--temporary' }
Invoke-DriverTool python $prepare

$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'MSVC x64 non disponibile' }
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
$sdk = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) "Windows Kits\10\Include\$version"
if (!(Test-Path "$sdk\shared\ks.h")) { throw "Windows SDK $version assente" }

Push-Location $base
try {
    $flags = @('/nologo', '/c', '/kernel', '/O2', '/GS', '/guard:cf', '/Zl', '/Zp8', '/GR-', '/X', '/std:c++17',
        '/D_AMD64_', '/DAMD64', '/D_WIN64', '/DWIN64', '/DUNICODE', '/D_UNICODE', '/DNTDDI_VERSION=0x0A000008',
        '/D_WIN32_WINNT=0x0A00', '/DWINVER=0x0A00', '/DKMDF_VERSION_MAJOR=1', '/DKMDF_VERSION_MINOR=31',
        '/DPC_IMPLEMENTATION', '/D_USE_WAVERT_', '/D_USE_IPortClsRuntimePower', '/D_NEW_DELETE_OPERATORS_',
        '/DDEBUG_LEVEL=DEBUGLVL_TERSE', '/DNDEBUG', '/DWINNT=1', '/DNT_INST=0',
        "/I$wdk\Include\$version\km", "/I$wdk\Include\$version\km\crt", "/I$wdk\Include\wdf\kmdf\1.31",
        "/I$wdk\Include\$version\shared", "/I$sdk\shared", "/I$sdk\ucrt", "/I$env:VCToolsInstallDir\include",
        "/I$src\Inc", "/I$src\Main", "/I$src\Filters", "/I$src\Utilities", "/I$PSScriptRoot")
    $sources = @('Main\adapter', 'Main\basetopo', 'Main\common', 'Main\mintopo', 'Main\minwavert',
        'Main\minwavertstream', 'Main\NewDelete', 'Filters\micarraytopo', 'Filters\speakertopo',
        'Utilities\hw', 'Utilities\kshelper')
    Invoke-DriverTool cl.exe ($flags + @($sources | ForEach-Object { "$src\$_.cpp" }))
    $objects = @($sources | ForEach-Object { "$(Split-Path $_ -Leaf).obj" })
    $link = @('/nologo', '/driver', '/subsystem:native,10.00', '/entry:FxDriverEntry', '/nodefaultlib', '/machine:x64',
        '/kernel', '/dynamicbase', '/nxcompat', '/guard:cf', '/opt:ref', '/opt:icf', '/release',
        "/out:$stage\ParallaxMic.sys", "/libpath:$wdk\Lib\$version\km\x64", "/libpath:$wdk\Lib\wdf\kmdf\x64\1.31",
        'wdfdriverentry.lib', 'wdfldr.lib', 'portcls.lib', 'stdunk.lib', 'ntoskrnl.lib', 'hal.lib', 'wmilib.lib',
        'wdmsec.lib', 'ksguid.lib', 'BufferOverflowFastFailK.lib', 'libcntpr.lib')
    Invoke-DriverTool link.exe ($link + $objects)
    Copy-Item -LiteralPath "$src\ParallaxMic.inf" -Destination $stage
    Invoke-DriverTool "$wdk\tools\$version\x64\infverif.exe" @('/w', "$stage\ParallaxMic.inf")
    Invoke-DriverTool "$wdk\bin\$version\x86\Inf2Cat.exe" @("/driver:$stage", '/os:10_X64')
    foreach ($ext in 'sys','inf','cat') {
        if ((Get-Item "$stage\ParallaxMic.$ext").Length -lt 256) { throw "File $ext incompleto" }
    }
    # Verifica i criteri di riconoscimento rispetto all'INF effettivo, senza installarlo.
    Invoke-DriverTool cl.exe @('/nologo', '/std:c++17', '/EHsc', '/O2', '/MT', '/guard:cf',
        '/D_WIN32_WINNT=0x0A00', "$PSScriptRoot\..\Source\RemoveMic.cpp", '/link', '/subsystem:windows',
        '/guard:cf', "/out:$base\ParallaxRemoveMic.exe", 'setupapi.lib', 'newdev.lib', 'shell32.lib', 'user32.lib')
    $probe = Start-Process -FilePath "$base\ParallaxRemoveMic.exe" -WorkingDirectory $stage -ArgumentList '--verify-inf' -WindowStyle Hidden -Wait -PassThru
    if ($probe.ExitCode -ne 0) { throw "Il programma di rimozione non riconosce ParallaxMic.inf" }
    Copy-Item -LiteralPath "$base\ParallaxRemoveMic.exe" -Destination $stage
    Copy-Item -LiteralPath "$base\LICENSE" -Destination "$stage\LICENSE-Microsoft.txt"
    Copy-Item -LiteralPath "$PSScriptRoot\..\LICENSE" -Destination "$stage\LICENSE"
    Copy-Item -LiteralPath "$PSScriptRoot\README.md" -Destination $stage
    if ($Temporary) { & "$PSScriptRoot\temporary.ps1" -Base $base -Stage $stage }
    Write-Host '::notice title=Parallax Stereo Mic::Pacchetto WaveRT x64 verificato con InfVerif e Inf2Cat.'
}
finally { Pop-Location }
