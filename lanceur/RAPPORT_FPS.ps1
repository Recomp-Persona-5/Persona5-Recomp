# Lit le dernier journal du jeu et ecrit rapport_fps.txt : configuration et FPS, sans nom, sans chemin, sans donnee du jeu.
# Reads the game's last log and writes rapport_fps.txt: setup and FPS, no name, no path, no game data. Nothing is sent.
param([string]$Scene, [string]$Journal, [switch]$SansQuestion)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$inv = [Globalization.CultureInfo]::InvariantCulture
function Format-Un($v) { $v.ToString('0.0', $inv) }
function Get-Mediane($v) { $t = @($v | Sort-Object); $m = [int][math]::Floor($t.Count / 2); if ($t.Count % 2) { $t[$m] } else { ($t[$m - 1] + $t[$m]) / 2 } }

if (-not $Journal) {
    $f = Get-ChildItem 'logs\run*.log' -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1
    if ($f) { $Journal = $f.FullName }
}
if (-not $Journal -or -not (Test-Path -LiteralPath $Journal)) { Write-Host 'Aucune partie trouvee : lancez le jeu une fois. / No session found: start the game once.'; exit 1 }

$mesures = @(); $depart = 30.0; $carte = ''; $limite = ''; $reglages = @{}; $version = ''; $ordre = 0; $titre = -1
foreach ($m in Select-String -LiteralPath $Journal -Pattern '^\[frametime\]|^\[autoboot\] done|adapter: |^\[cadence\] P5_FPS=|^\[bat\] ') {
    $l = $m.Line
    if ($l -match '^\[frametime\] t=(\d+)s ([\d.]+) fps, mean [\d.]+ ms, worst ([\d.]+) ms, (\d+) of (\d+) frames') {
        $mesures += [pscustomobject]@{ T = [double]$Matches[1]; Fps = [double]::Parse($Matches[2], $inv); Pire = [double]::Parse($Matches[3], $inv); Lentes = [int]$Matches[4]; Images = [int]$Matches[5] }
    } elseif ($l -match '^\[autoboot\] done') { $titre = $mesures.Count }
    elseif ($l -match 'adapter: (.+?) \((\d+) MB\), driver ([\d.]+)') { $carte = "$($Matches[1]), driver $($Matches[3])" }
    elseif ($l -match '^\[cadence\] P5_FPS=(0|30|60)$') { $limite = $Matches[1] }
    elseif ($l -match '^\[bat\] reglages (.+)$') { foreach ($p in $Matches[1] -split ' ') { $k, $v = $p -split '=', 2; $reglages[$k] = $v } }
    elseif ($l -match '^\[bat\] version-([\w.-]+)$') { $version = $Matches[1] }
}
# Le demarrage et les logos ne comptent pas.
if ($titre -ge 0) { $jeu = @($mesures | Select-Object -Skip ($titre + 1)) } else { $jeu = @($mesures | Where-Object { $_.T -gt $depart }) }
if ($jeu.Count -lt 2) { Write-Host 'Partie trop courte : jouez au moins une minute. / Session too short: play for at least a minute.'; exit 1 }

$source = ''
if (-not $reglages.Count -and (Test-Path 'REGLAGES.txt')) {
    $source = ' (current setting)'   # le journal ne le dit pas : le joueur a pu le changer depuis
    foreach ($l in Get-Content 'REGLAGES.txt') { if ($l -match '^(RSX_SCALE|RSX_DISPLAY|RSX_MSAA)=(.*)$') { $reglages[$Matches[1]] = $Matches[2].Trim() } }
}
if (-not $version) { $f = Get-ChildItem 'version-*.txt' | Select-Object -First 1; $version = if ($f) { $f.BaseName.Substring(8) } else { 'unknown' } }
$echelle = 1.0; [void][double]::TryParse("$($reglages['RSX_SCALE'])", [Globalization.NumberStyles]::Float, $inv, [ref]$echelle); if ($echelle -le 0) { $echelle = 1.0 }
$resolution = "$([int](720 * $echelle))p$source"
$texteLimite = switch ($limite) { '0' { 'none' } '' { 'unknown' } default { $limite } }
$cpu = ((Get-CimInstance Win32_Processor | Select-Object -First 1).Name -replace '\((R|TM)\)|CPU|@.*$', '' -replace '\s+', ' ').Trim()
$ram = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 1)
$windows = (Get-CimInstance Win32_OperatingSystem).Caption -replace '^Microsoft ', ''
if (-not $carte) { $carte = 'unknown' }

if (-not $Scene -and -not $SansQuestion) { $Scene = Read-Host 'Ou etiez-vous pendant la derniere minute ? / Where were you during the last minute?' }
if (-not $Scene) { $Scene = 'not given' }
$Scene = ($Scene -replace '[|\r\n`]', ' ').Trim()

function Get-Ligne($nom, $v) {
    $images = ($v | Measure-Object Images -Sum).Sum; $lentes = ($v | Measure-Object Lentes -Sum).Sum
    '{0}: {1} FPS (min {2}, max {3}), longest frame {4} ms, {5}% of frames over 34 ms, {6} s' -f $nom, (Format-Un (Get-Mediane $v.Fps)),
        (Format-Un ($v | Measure-Object Fps -Minimum).Minimum), (Format-Un ($v | Measure-Object Fps -Maximum).Maximum),
        (Format-Un ($v | Measure-Object Pire -Maximum).Maximum), (Format-Un (100.0 * $lentes / [math]::Max(1, $images))), (5 * $v.Count)
}
$fin = @($jeu | Select-Object -Last 12)
$rapport = @(
    '### Persona 5 Recomp : FPS report'
    "Version: $version"
    "Processor: $cpu"
    "Graphics card: $carte"
    "Memory: $($ram.ToString($inv)) GB"
    "System: $windows"
    "Settings: $resolution, FPS limit $texteLimite"
    "Scene: $Scene"
    (Get-Ligne 'Last minute' $fin)
    (Get-Ligne 'Whole session' $jeu)
)
[IO.File]::WriteAllLines("$PSScriptRoot\rapport_fps.txt", $rapport)
$rapport | ForEach-Object { Write-Host $_ }
Write-Host ''
Write-Host 'Enregistre dans rapport_fps.txt. Rien n''a ete envoye. / Saved to rapport_fps.txt. Nothing was sent.' -ForegroundColor Green
if ($SansQuestion) { exit 0 }
try { Set-Clipboard -Value ($rapport -join "`r`n"); Write-Host 'Deja copie : Ctrl+V pour le coller. / Already copied: Ctrl+V to paste it.' } catch { }
if ((Read-Host 'Ouvrir la page GitHub pour le coller ? (o/n) / Open the GitHub page to paste it? (y/n)') -match '^[oy]') {
    Start-Process 'https://github.com/Recomp-Persona-5/Persona5-Recomp/issues/new?template=fps.yml'
}
