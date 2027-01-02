<#
.SYNOPSIS
  Construit Persona 5 Recomp sous Windows à partir de votre propre disque.
.DESCRIPTION
  Télécharge des outils portables (empreintes SHA-256 vérifiées), extrait l'ISO,
  déchiffre l'EBOOT, recompile le jeu et prépare un dossier prêt à lancer.
  Rien n'est installé dans Windows : tout va dans le dossier de travail.
  Relancer la commande reprend là où elle s'est arrêtée.
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File installer.ps1 -Iso "D:\Persona 5.iso"
#>
param(
    [string]$Iso,
    [string]$Travail = (Join-Path $PSScriptRoot 'travail'),
    # Compilations simultanées ; 0 : selon le processeur et la mémoire.
    [int]$Taches = 0,
    # Garde la fenêtre ouverte à la fin (utilisé par le lanceur).
    [switch]$Pause,
    # Prépare seulement les outils et le toolkit, sans disque (vérification automatique).
    [switch]$OutilsSeulement
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Toolkit = @{ Url = 'https://github.com/dysasm/ps3recomp-ce.git'; Commit = '59e4dda88f0c79de2f0751a8bd1991382cef9bbd' }
$Outils = @(
    @{ Nom = 'winlibs'   # clang, CMake, Ninja, MinGW-w64
       Url = 'https://github.com/brechtsanders/winlibs_mingw/releases/download/16.2.0posix-23.1.3-14.0.0-ucrt-r3/winlibs-x86_64-posix-seh-gcc-16.2.0-llvm-23.1.3-mingw-w64ucrt-14.0.0-r3.7z'
       Sha = '122a0693808e426336ccf876434a26071c1780b6d1a50f544f54097409c35bf6' },
    @{ Nom = 'rpcs3'     # sert seulement à déchiffrer l'EBOOT
       Url = 'https://github.com/RPCS3/rpcs3-binaries-win/releases/download/build-726ef09504caf7c6f39311bfaccc845e7862b69b/rpcs3-v0.0.44-20816-726ef095_win64_msvc.7z'
       Sha = '892547bec5caaf6266d8fb77bf8369190fdbd24620fd8216a59f33906613923e' },
    @{ Nom = 'ffmpeg'    # vidéos du jeu, chargé à l'exécution
       Url = 'https://github.com/GyanD/codexffmpeg/releases/download/9.1/ffmpeg-9.1-full_build-shared.7z'
       Sha = '6bc6f09cd4379ed914489728044c1e0115861a9d47f7a1c07d71b8bec02708d7' },
    @{ Nom = 'python'    # paquet NuGet officiel de Python, sans installation
       Url = 'https://api.nuget.org/v3-flatcontainer/python/3.13.7/python.3.13.7.nupkg'
       Sha = 'e74272a824e23702dfb5f3e11c3660ceabac7487e3366d4551391db5cd762853' },
    @{ Nom = 'sdl3'      # manettes PlayStation, Xbox, Switch et autres
       Url = 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-mingw.zip'
       Sha = '18ae5d4d6fd5ee3d2f1b1333d317f849a3e0ac4dc1c607e2d8adc20a652ad24f' }
)
# Ouvre les .7z : le tar.exe de certains Windows ne sait pas lire leur compression (LZMA).
$SeptZip = @{ Url = 'https://github.com/ip7z/7zip/releases/download/26.07/7zr.exe'
              Sha = '62eaefc9b69b9e9946438f552ba465521988c10611ed5e703e6bbb15747f2beb' }
# Disposition des touches des manettes moins connues (SDL_GameControllerDB, licence zlib).
$Manettes = @{ Url = 'https://raw.githubusercontent.com/mdqinc/SDL_GameControllerDB/ad9777100860e892d4970b7061e0efddd08f9f8a/gamecontrollerdb.txt'
               Sha = 'c1f20cc2d80da42dcd056aaa95b4f1f1faa40eee7bb1bc8584b9633919b913b8' }

# RecompLauncher lit les lignes « progress <0 à 1> <texte> » et les erreurs en UTF-8.
if ($env:RECOMPLAUNCHER) { [Console]::OutputEncoding = New-Object Text.UTF8Encoding $false }
trap {
    Write-Host "`
ERREUR / ERROR : $_" -ForegroundColor Red
    if ($Pause) { Read-Host 'Entrée pour fermer / Enter to close' | Out-Null }
    exit 1
}
function Write-Etape($texte, $part = 0) {
    Write-Host "`
== $texte" -ForegroundColor Cyan
    if ($env:RECOMPLAUNCHER) { [Console]::Out.WriteLine('progress {0} {1}', $part.ToString([Globalization.CultureInfo]::InvariantCulture), $texte) }
}
function Invoke-Outil {
    param([string]$Programme, [string[]]$Arguments)
    & $Programme @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Échec de $(Split-Path -Leaf $Programme) (code $LASTEXITCODE)." }
}
# Un fichier à l'empreinte vérifiée, téléchargé une seule fois.
function Get-Fichier($url, $sha, $fichier) {
    if (-not (Test-Path $fichier)) {
        Write-Host "  téléchargement de $(Split-Path -Leaf $fichier)..."
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile "$fichier.partiel"
        Move-Item -Force "$fichier.partiel" $fichier
    }
    if ((Get-FileHash $fichier -Algorithm SHA256).Hash -ne $sha) {
        Remove-Item $fichier
        throw "Téléchargement abîmé : $(Split-Path -Leaf $fichier). Relancez. / Damaged download, run it again."
    }
}
function Get-Outil($o) {
    $dossier = Join-Path $Travail "outils\$($o.Nom)"
    $temoin = Join-Path $dossier '.sha256'
    if ((Test-Path $temoin) -and ((Get-Content $temoin) -eq $o.Sha)) { return $dossier }
    $archive = Join-Path $Travail "telechargements\$(Split-Path -Leaf $o.Url)"
    Get-Fichier $o.Url $o.Sha $archive
    New-Item -ItemType Directory -Force $dossier | Out-Null
    if ($archive -like '*.7z') {
        $7zr = Join-Path $Travail 'telechargements\7zr-26.07.exe'
        Get-Fichier $SeptZip.Url $SeptZip.Sha $7zr
        Invoke-Outil $7zr @('x', '-y', '-bso0', '-bsp0', "-o$dossier", $archive) | Out-Host
    } else { Invoke-Outil "$env:SystemRoot\System32\tar.exe" @('-xf', $archive, '-C', $dossier) | Out-Host }
    Set-Content $temoin $o.Sha
    return $dossier
}

# ---------------------------------------------------------------- vérifications
if (-not $OutilsSeulement) {
    if (-not $Iso) { throw "Indiquez votre ISO / give your ISO: -Iso 'D:\Persona 5.iso'" }
    $Iso = (Resolve-Path -LiteralPath $Iso).Path
}
New-Item -ItemType Directory -Force $Travail, "$Travail\telechargements" | Out-Null
$Travail = (Resolve-Path -LiteralPath $Travail).Path

$Jeu = Join-Path $Travail 'jeu'
$Elf = Join-Path $Jeu 'input\EBOOT.elf'
$Gen = Join-Path $Travail 'gen'
$Build = Join-Path $Travail 'build'
# La version à télécharger contient le toolkit déjà corrigé ; un clone du dépôt le récupère avec Git.
$CeFourni = Join-Path $PSScriptRoot 'ps3recomp-ce'
$Ce = if (Test-Path "$CeFourni\tools\ppu_lifter.py") { $CeFourni } else { Join-Path $Travail 'ps3recomp-ce' }
$Port = Join-Path $PSScriptRoot 'port'

# La place, avant une heure de travail plutôt qu'au milieu. Un jeu déjà extrait a pris la sienne.
if (-not $OutilsSeulement -and -not (Test-Path "$Jeu\Game")) {
    $libre = try { (New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($Travail))).AvailableFreeSpace } catch { $null }   # dossier réseau
    if ($null -ne $libre -and $libre -lt 40GB) {
        throw "Il faut 40 Go libres, il en reste $([math]::Floor($libre / 1GB)). / 40 GB of free space needed, $([math]::Floor($libre / 1GB)) left."
    }
}

Write-Etape '1/7 Outils / tools' 0.01
$dossiers = @{}
foreach ($o in $Outils) { $dossiers[$o.Nom] = Get-Outil $o }
$env:PATH = "$($dossiers.winlibs)\mingw64\bin;$env:PATH"
$Python = "$($dossiers.python)\tools\python.exe"
$Ffmpeg = (Get-ChildItem $dossiers.ffmpeg -Directory | Where-Object { Test-Path "$($_.FullName)\include\libavcodec" }).FullName

$Sdl = (Get-ChildItem $dossiers.sdl3 -Directory | Select-Object -First 1).FullName + '\x86_64-w64-mingw32'
$profils = Join-Path $Travail "telechargements\manettes-$($Manettes.Sha.Substring(0, 8)).txt"
Get-Fichier $Manettes.Url $Manettes.Sha $profils

Write-Etape '2/7 Toolkit ps3recomp-ce' 0.08
$patch = Join-Path $PSScriptRoot 'patches\ps3recomp-ce.patch'
$version = "$($Toolkit.Commit) $((Get-FileHash $patch -Algorithm SHA256).Hash)"
$temoin = Join-Path $Travail 'toolkit.txt'
if ($Ce -ne $CeFourni -and (-not (Test-Path $temoin) -or (Get-Content $temoin) -ne $version)) {
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) { throw 'Git est introuvable / Git is missing: https://git-scm.com/download/win' }
    if (-not (Test-Path "$Ce\.git")) { Invoke-Outil git @('clone', '--quiet', '-c', 'core.autocrlf=false', $Toolkit.Url, $Ce) }
    Invoke-Outil git @('-C', $Ce, 'fetch', '--quiet', 'origin')
    Invoke-Outil git @('-C', $Ce, 'checkout', '--quiet', '--force', $Toolkit.Commit)
    # Retire les fichiers ajoutés par une version précédente du correctif.
    Invoke-Outil git @('-C', $Ce, 'clean', '-fdq')
    Invoke-Outil git @('-C', $Ce, 'apply', '--ignore-whitespace', $patch)
    Set-Content $temoin $version
}

# Nos outils et Windows, rien d'autre : avec COMPILER_PATH, clang prenait le « ld » d'un autre programme du joueur.
$env:PATH = "$($dossiers.winlibs)\mingw64\bin;$env:SystemRoot\System32;$env:SystemRoot;$env:SystemRoot\System32\WindowsPowerShell\v1.0"
foreach ($v in 'COMPILER_PATH', 'GCC_EXEC_PREFIX', 'CCC_OVERRIDE_OPTIONS', 'CC', 'CXX', 'CFLAGS', 'CXXFLAGS', 'CPPFLAGS', 'LDFLAGS', 'CPATH', 'C_INCLUDE_PATH', 'CPLUS_INCLUDE_PATH', 'LIBRARY_PATH', 'CMAKE_PREFIX_PATH', 'PYTHONHOME', 'PYTHONPATH') {
    Remove-Item "Env:$v" -ErrorAction SilentlyContinue
}

if ($OutilsSeulement) {
    Invoke-Outil $Python @('--version')
    Invoke-Outil clang @('--version')
    Invoke-Outil cmake @('--version')
    foreach ($f in "$Sdl\bin\SDL3.dll", "$Sdl\lib\cmake\SDL3\SDL3Config.cmake", $profils) { if (-not (Test-Path $f)) { throw "$f manque" } }
    Write-Host 'Outils prêts / tools ready' -ForegroundColor Green
    exit 0
}

Write-Etape '3/7 Disque / disc' 0.1
Invoke-Outil $Python @("$PSScriptRoot\outils\extraire_iso.py", $Iso, "$Jeu\Game")
if (-not (Test-Path $Elf)) {
    New-Item -ItemType Directory -Force "$Jeu\input" | Out-Null
    Copy-Item "$Jeu\Game\PS3_GAME\USRDIR\EBOOT.BIN" "$Jeu\input\EBOOT.BIN"
    Start-Process -Wait -WindowStyle Hidden "$($dossiers.rpcs3)\rpcs3.exe" -ArgumentList '--decrypt', "`"$Jeu\input\EBOOT.BIN`""
    if (-not (Test-Path $Elf)) { throw "RPCS3 n'a pas pu déchiffrer EBOOT.BIN." }
}

Write-Etape '4/7 Recompilation du code du jeu / recompiling the game code' 0.3
$empreinte = "$version $((Get-FileHash $Elf -Algorithm SHA256).Hash) $((Get-FileHash "$Port\lift_jobs.py").Hash) $((Get-FileHash "$Port\fps60.json").Hash)"
$temoin = Join-Path $Gen 'version.txt'
if (-not (Test-Path $temoin) -or (Get-Content $temoin) -ne $empreinte -or -not (Test-Path "$Port\jobs\p5_jobs.c")) {
    $t = "$Ce\tools"
    Invoke-Outil $Python @("$t\ppu_loader.py", $Elf, '-o', "$Gen\analyse")
    # Fin de la dernière section exécutable : au-delà, ce sont des données et non du code.
    $fin = & $Python "$PSScriptRoot\outils\fin_du_code.py" $Elf
    if ($LASTEXITCODE -ne 0) { throw "Sections de l'EBOOT illisibles." }
    Invoke-Outil $Python @("$t\ppu_lifter.py", $Elf, '--functions', "$Gen\analyse\EBOOT.functions.json",
        '--hle-stubs', "$Gen\analyse\EBOOT.imports.json", '--code-end', $fin, '--chunks', '96',
        '--insn-patches', "$Port\fps60.json", '-o', "$Gen\recompiled")
    Invoke-Outil $Python @("$Port\lift_jobs.py", $Elf, $t, "$Port\jobs", '--regcache')
    Set-Content $temoin $empreinte
}

Write-Etape '5/7 Compilation, longue la première fois / compiling, slow the first time' 0.4
if ($Taches -le 0) {
    $go = [math]::Floor((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
    $Taches = [math]::Max(1, [math]::Min([Environment]::ProcessorCount, $go - 3))
}
$cm = { param($p) $p -replace '\\', '/' }   # CMake attend des barres obliques
# CMake refuse une compilation commencée dans un autre dossier (zip déplacé, nouvelle version) : la recommencer.
$cache = Join-Path $Build 'CMakeCache.txt'
if (Test-Path $cache) {
    $lignes = Get-Content $cache -Encoding UTF8
    if ($lignes -notcontains "CMAKE_HOME_DIRECTORY:INTERNAL=$(& $cm $Port)" -or $lignes -notcontains "CMAKE_CACHEFILE_DIR:INTERNAL=$(& $cm $Build)") {
        Remove-Item $cache
        Remove-Item (Join-Path $Build 'CMakeFiles') -Recurse -Force -ErrorAction SilentlyContinue
    }
}
Invoke-Outil cmake @('-S', $Port, '-B', $Build, '-G', 'Ninja',
    "-DCMAKE_TOOLCHAIN_FILE=$(& $cm "$PSScriptRoot\outils\mingw-natif.cmake")",
    "-DPS3RECOMP_DIR=$(& $cm $Ce)", "-DRECOMP_DIR=$(& $cm "$Gen\recompiled")", "-DPORT_SPU_INPUTS=$(& $cm $Elf)",
    "-DPython3_EXECUTABLE=$(& $cm $Python)",
    '-DPS3RECOMP_X86_LEVEL=x86-64-v3',   # AVX2
    '-DPS3RECOMP_PAD_SDL3=ON', "-DSDL3_DIR=$(& $cm "$Sdl\lib\cmake\SDL3")",
    '-DPS3RECOMP_FFMPEG_RUNTIME=ON', "-DPS3RECOMP_FFMPEG_INCLUDE_DIR=$(& $cm "$Ffmpeg\include")")
Invoke-Outil ninja @('-C', $Build, '-j', "$Taches")

Write-Etape '6/7 Assemblage / putting it together' 0.9
Copy-Item "$Build\MyGameRecomp.exe" "$Jeu\Persona5Recomp.exe"
Copy-Item "$Sdl\bin\SDL3.dll" $Jeu
Copy-Item $profils "$Jeu\gamecontrollerdb.txt"
Copy-Item "$PSScriptRoot\lanceur\LANCER.bat" $Jeu
Copy-Item "$PSScriptRoot\lanceur\RAPPORT_FPS.bat", "$PSScriptRoot\lanceur\RAPPORT_FPS.ps1", "$PSScriptRoot\lanceur\LANCER.sh" $Jeu
if (-not (Test-Path "$Jeu\REGLAGES.txt")) { Copy-Item "$PSScriptRoot\lanceur\REGLAGES.txt" $Jeu }   # garde ceux du joueur
foreach ($dll in 'avcodec-*.dll', 'avutil-*.dll', 'swresample-*.dll') { Copy-Item "$Ffmpeg\bin\$dll" $Jeu }

# Les shaders du jeu, compilés d'avance : sinon l'image s'arrête la première fois qu'une scène en a besoin. Chemins
# relatifs, pour un dossier au nom accentué. Un échec n'empêche pas de jouer.
Write-Etape '7/7 Préparation des shaders, quelques minutes / preparing shaders, a few minutes' 0.91
New-Item -ItemType Directory -Force "$Jeu\shaders" | Out-Null
Push-Location -LiteralPath $Jeu
$env:PS3RECOMP_DXBC_CACHE = 'shaders'
$prets = $false
try {
    & .\Persona5Recomp.exe --shaders 'Game\PS3_GAME\USRDIR\PS3.CPK' 'input\EBOOT.elf' | ForEach-Object {
        if ($_ -match '^shaders (\d+)$') {
            if ($env:RECOMPLAUNCHER) { [Console]::Out.WriteLine('progress {0} 7/7 Shaders {1} %', (0.91 + 0.0009 * $Matches[1]).ToString([Globalization.CultureInfo]::InvariantCulture), $Matches[1]) }
            elseif ($Matches[1] % 10 -eq 0) { Write-Host "$($Matches[1]) %" }
        } else { Write-Host $_ }
    }
    $prets = $LASTEXITCODE -eq 0
} catch { Write-Host $_ }   # un antivirus qui bloque l'exe, par exemple
if (-not $prets) { Write-Host 'Shaders non préparés : ils le seront pendant le jeu. / Shaders not prepared: they will be while playing.' -ForegroundColor Yellow }
Pop-Location

# Le lanceur et RecompLauncher savent par ce fichier que le jeu compilé est bien celui de cette version.
Remove-Item "$Jeu\version-*.txt"
Set-Content "$Jeu\version-$((Get-Content "$PSScriptRoot\lanceur\VERSION.txt" -TotalCount 1).Trim()).txt" (Get-Date -Format s)

Write-Host "`nTerminé / done: $Jeu\LANCER.bat" -ForegroundColor Green
if ($Pause) { Read-Host 'Entrée pour fermer / Enter to close' | Out-Null }
