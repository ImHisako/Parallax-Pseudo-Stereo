# Richiamato da build.ps1 nell'ambiente MSVC inizializzato dal job WaveRT.
param([Parameter(Mandatory)][string]$Base, [Parameter(Mandatory)][string]$Stage)
$ErrorActionPreference = 'Stop'

# Inf2Cat crea un catalogo di integrità. Verificare che non abbia firmatari.
$catalog = [System.Security.Cryptography.Pkcs.SignedCms]::new()
$catalog.Decode([IO.File]::ReadAllBytes("$Stage\ParallaxMic.cat"))
if ($catalog.SignerInfos.Count -ne 0) { throw 'Il catalogo contiene una firma' }
$hashes = foreach ($ext in 'inf','sys','cat') {
    '"' + (Get-FileHash -LiteralPath "$Stage\ParallaxMic.$ext" -Algorithm SHA256).Hash + '"'
}
$header = 'constexpr const char* expectedHashes[] = { ' + ($hashes -join ', ') + ' };'
Set-Content -LiteralPath "$Base\PackageHashes.h" -Value $header -Encoding ascii
Invoke-DriverTool cl.exe @('/nologo', '/std:c++17', '/EHsc', '/O2', '/MT', '/guard:cf',
    '/D_WIN32_WINNT=0x0A00', '/DWINVER=0x0A00', '/DNTDDI_VERSION=0x0A000008', "/I$Base",
    "$PSScriptRoot\DevSession.cpp", '/link', '/subsystem:windows', '/guard:cf',
    "/out:$Stage\ParallaxMicDev.exe", 'setupapi.lib', 'newdev.lib', 'shell32.lib', 'user32.lib',
    'swdevice.lib', 'cfgmgr32.lib', 'bcrypt.lib')
foreach ($file in 'ParallaxMic.sys','ParallaxMicDev.exe','ParallaxRemoveMic.exe') {
    $stream = [IO.File]::OpenRead("$Stage\$file")
    try {
        $pe = [System.Reflection.PortableExecutable.PEReader]::new($stream)
        try {
            if ($pe.PEHeaders.PEHeader.CertificateTableDirectory.Size -ne 0) {
                throw "Firma incorporata inattesa in $file"
            }
        } finally { $pe.Dispose() }
    } finally { $stream.Dispose() }
}
$verify = Start-Process -FilePath "$Stage\ParallaxMicDev.exe" -ArgumentList '--verify' -WindowStyle Hidden -Wait -PassThru
if ($verify.ExitCode -ne 0) { throw 'Verifica del pacchetto temporaneo fallita' }
# Prova negativa esclusivamente su una copia di lavoro, senza operazioni PnP.
$fixture = (New-Item -ItemType Directory -Force "$Base\fixture").FullName
foreach ($file in 'ParallaxMic.sys','ParallaxMic.inf','ParallaxMic.cat','ParallaxMicDev.exe') {
    Copy-Item -LiteralPath "$Stage\$file" -Destination $fixture -Force
}
[IO.File]::AppendAllText("$fixture\ParallaxMic.inf", 'changed')
$verify = Start-Process -FilePath "$fixture\ParallaxMicDev.exe" -ArgumentList '--verify' -WindowStyle Hidden -Wait -PassThru
if ($verify.ExitCode -ne 1) { throw 'La copia alterata deve essere rifiutata' }
Write-Host '::notice title=Sessione temporanea::SYS ed EXE senza firma, zero firmatari CAT. Pacchetto riconosciuto e copia alterata respinta. Nessuna installazione.'
