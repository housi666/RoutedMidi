# RoutedMidi v0.2.11.9 · Build 105 · 2026-12-30 · Veröffentlichen-Skript (Regel P60)
# Legt das GitHub-Release zum Setup in "fertig" an und räumt danach alte Releases auf:
# Das neueste und das vorletzte Release bleiben, ältere werden gelöscht, die Tags bleiben alle.
#
#   .\veroeffentlichen.ps1 -Probelauf                      prüft nur und zeigt, was passieren würde
#   .\veroeffentlichen.ps1 -Notizen notizen.md             veröffentlicht, fragt vorher nach
#   .\veroeffentlichen.ps1 -Notizen notizen.md -Freigegeben   ohne Nachfrage (nur nach Housis direktem Ja)
#
# Schlägt vor dem Aufräumen etwas fehl, wird nichts gelöscht. Reaper-Dateien (.rpp) fasst das Skript nie an.
[CmdletBinding()]
param(
    [switch] $Probelauf,
    [string] $Notizen,
    [switch] $Freigegeben
)

$ErrorActionPreference = 'Stop'
$repo = 'housi666/RoutedMidi'                 # fest, nie ein anderes Repo
$behalten = 2                                 # neuestes und vorletztes Release
Set-Location -LiteralPath $PSScriptRoot

function Invoke-Tool([string] $Programm, [string[]] $Argumente) {
    $aus = & $Programm @Argumente
    if ($LASTEXITCODE -ne 0) { throw "$Programm $($Argumente -join ' ') ist fehlgeschlagen (Code $LASTEXITCODE)" }
    $aus
}

function Get-Releases {
    $json = (Invoke-Tool 'gh' @('release', 'list', '--repo', $repo, '--limit', '200', '--json', 'tagName,name,publishedAt,isDraft,isLatest')) -join "`n"
    $liste = ConvertFrom-Json $json           # eigene Zeile: PowerShell 5.1 gibt das Array sonst als ein Objekt weiter
    @($liste | Where-Object { -not $_.isDraft } | Sort-Object { [datetime] $_.publishedAt } -Descending)
}

function Get-RemoteTags {
    @(Invoke-Tool 'git' @('ls-remote', '--tags', 'origin') | Sort-Object)
}

function Show-Aufraeumen($Bleiben, $Weg) {
    Write-Host 'Aufräumen auf GitHub:'
    foreach ($r in $Bleiben) { Write-Host "  bleibt:          $($r.tagName)  $($r.name)" }
    foreach ($r in $Weg)     { Write-Host "  wird gelöscht:   $($r.tagName)  $($r.name)  (Tag bleibt)" }
    if (@($Weg).Count -eq 0) { Write-Host '  nichts zu löschen' }
}

try {
    # ---------- 1. Prüfen (ändert nichts) ----------
    $probleme = New-Object Collections.Generic.List[string]

    $cmake = [IO.File]::ReadAllText("$PSScriptRoot\CMakeLists.txt")
    $version = [regex]::Match($cmake, 'project\(RoutedMidi VERSION ([0-9.]+)').Groups[1].Value
    $build   = [regex]::Match($cmake, 'set\(ROUTEDMIDI_BUILD (\d+)\)').Groups[1].Value
    if (-not $version -or -not $build) { throw 'Version oder Build nicht in CMakeLists.txt gefunden' }
    $tag = "v$version"
    $setupName = "RoutedMidi-Setup-$tag-Build$build.exe"
    $setup = "$PSScriptRoot\fertig\$setupName"
    Write-Host "Quellstand: $tag · Build $build"

    $origin = Invoke-Tool 'git' @('remote', 'get-url', 'origin')
    if ($origin -notmatch 'github\.com[:/]housi666/RoutedMidi(\.git)?/?$') { $probleme.Add("origin zeigt nicht auf $repo, sondern auf $origin") }

    if (@(Invoke-Tool 'git' @('status', '--porcelain')).Count -gt 0) { $probleme.Add('Es gibt Änderungen, die nicht committet sind') }
    $commit = Invoke-Tool 'git' @('rev-parse', 'HEAD')
    $github = (@(Invoke-Tool 'git' @('ls-remote', 'origin', 'refs/heads/main')) -join '').Split("`t")[0]
    if ($commit -ne $github) { $probleme.Add('Der lokale Stand ist nicht gleich wie main auf GitHub (nicht gepusht?)') }

    $setups = @(Get-ChildItem -LiteralPath "$PSScriptRoot\fertig" -Filter 'RoutedMidi-Setup-*.exe' -ErrorAction SilentlyContinue)
    $setupDa = Test-Path -LiteralPath $setup
    if (-not $setupDa) {
        $probleme.Add("In fertig liegt nicht $setupName, sondern: " + $(if ($setups.Count) { $setups.Name -join ', ' } else { 'kein Setup' }) + '. Zuerst bauen')
    }
    else {
        # Wurde nach dem Bauen noch etwas geändert, das ins Programm gehört?
        $gebaut = (Get-Item -LiteralPath $setup).LastWriteTime
        $quellen = @(Get-ChildItem Source, Logos -Recurse -File) + @(Get-Item CMakeLists.txt, Rechtstexte.txt, installer\RoutedMidi.iss)
        $neuer = @($quellen | Where-Object { $_.LastWriteTime -gt $gebaut })
        if ($neuer.Count) { $probleme.Add('Nach dem Bauen geändert, bitte neu bauen: ' + ($neuer.Name -join ', ')) }
    }

    $releases = @(Get-Releases)
    $tagsVorher = @(Get-RemoteTags)
    if ($releases.tagName -contains $tag) { $probleme.Add("Das Release $tag gibt es schon") }
    elseif (@($tagsVorher | Where-Object { $_.EndsWith("refs/tags/$tag") }).Count) { $probleme.Add("Den Tag $tag gibt es schon, aber ohne Release") }

    if (-not $Probelauf) {
        if (-not $Notizen -or -not (Test-Path -LiteralPath $Notizen)) { $probleme.Add('Datei mit den Release-Notizen fehlt (-Notizen Datei.md)') }
        else { $Notizen = (Resolve-Path -LiteralPath $Notizen).Path }
    }

    if ($setupDa) {
        $hash = (Get-FileHash -LiteralPath $setup -Algorithm SHA256).Hash.ToLower()
        $defender = Get-ChildItem 'C:\ProgramData\Microsoft\Windows Defender\Platform\*\MpCmdRun.exe' -ErrorAction SilentlyContinue |
                    Sort-Object LastWriteTime | Select-Object -Last 1 -ExpandProperty FullName
        if (-not $defender) { $defender = 'C:\Program Files\Windows Defender\MpCmdRun.exe' }
        if (-not (Test-Path -LiteralPath $defender)) { $probleme.Add('Defender nicht gefunden, Setup nicht geprüft') }
        else {
            & $defender -Scan -ScanType 3 -File $setup -DisableRemediation | Out-Null
            if ($LASTEXITCODE -ne 0) { $probleme.Add("Defender meldet einen Fund oder Fehler (Code $LASTEXITCODE)") }
            else { Write-Host 'Defender: kein Fund' }
        }
        Write-Host "Setup: $setupName"
        Write-Host "SHA-256: $hash"
    }

    if ($probleme.Count) {
        Write-Host ''
        Write-Host 'ABGEBROCHEN, nichts veröffentlicht und nichts gelöscht:' -ForegroundColor Red
        foreach ($p in $probleme) { Write-Host "  - $p" -ForegroundColor Red }
        exit 1
    }

    # Vorschau: Das neue Release zählt als neuestes, vom Bestand bleibt also eines weniger
    $neu = [pscustomobject] @{ tagName = $tag; name = "RoutedMidi $tag · Build $build (neu)" }
    Show-Aufraeumen (@($neu) + @($releases | Select-Object -First ($behalten - 1))) @($releases | Select-Object -Skip ($behalten - 1))

    if ($Probelauf) {
        Write-Host ''
        Write-Host "PROBELAUF in Ordnung: $tag könnte veröffentlicht werden. Es wurde nichts geändert." -ForegroundColor Green
        exit 0
    }

    if (-not $Freigegeben) {
        if ((Read-Host "$tag jetzt veröffentlichen und die Liste oben aufräumen? (ja/nein)") -ne 'ja') {
            Write-Host 'Abgebrochen, nichts geändert.'
            exit 1
        }
    }

    # ---------- 2. Veröffentlichen ----------
    Invoke-Tool 'gh' @('release', 'create', $tag, $setup, '--repo', $repo, '--target', $commit,
                       '--title', "RoutedMidi $tag · Build $build", '--notes-file', $Notizen, '--latest') | Write-Host

    # ---------- 3. Kontrollieren ----------
    $online = ConvertFrom-Json ((Invoke-Tool 'gh' @('api', "repos/$repo/releases/latest")) -join "`n")
    $dateien = @($online.assets)
    if ($online.tag_name -ne $tag -or $online.draft -or $online.prerelease) { throw "$tag ist nicht das neueste Release. Nichts gelöscht, bitte auf GitHub nachsehen" }
    if ($dateien.Count -ne 1 -or $dateien[0].name -ne $setupName) { throw 'Am Release hängt nicht genau das Setup. Nichts gelöscht' }
    if ($dateien[0].digest -ne "sha256:$hash") { throw 'Prüfsumme auf GitHub stimmt nicht mit der lokalen Datei überein. Nichts gelöscht' }
    Write-Host "Release online, Prüfsumme stimmt: $($online.html_url)" -ForegroundColor Green

    # ---------- 4. Aufräumen ----------
    $releases = @(Get-Releases)
    if ($releases[0].tagName -ne $tag) { throw 'Reihenfolge der Releases unklar. Nichts gelöscht' }
    $tagsVorher = @(Get-RemoteTags)
    $weg = @($releases | Select-Object -Skip $behalten)
    Show-Aufraeumen @($releases | Select-Object -First $behalten) $weg
    foreach ($r in $weg) {
        Invoke-Tool 'gh' @('release', 'delete', $r.tagName, '--repo', $repo, '--yes') | Out-Null   # ohne --cleanup-tag
        Write-Host "  gelöscht: $($r.tagName)"
    }

    $uebrig = @(Get-Releases)
    if (@($uebrig | Where-Object { $weg.tagName -contains $_.tagName }).Count) { throw 'Nicht alle alten Releases wurden gelöscht, bitte auf GitHub nachsehen' }
    Write-Host "Releases auf GitHub: $($uebrig.tagName -join ', ')"

    $tagsNachher = @(Get-RemoteTags)
    if (Compare-Object $tagsVorher $tagsNachher) { throw 'Die Tags sind nicht mehr dieselben wie vorher, bitte auf GitHub nachsehen' }
    Write-Host "Tags unverändert: $($tagsNachher.Count)"

    # Lokal bleibt nur die neueste Version: ältere Setups in den Papierkorb (nur RoutedMidi-Setup-*.exe)
    Add-Type -AssemblyName Microsoft.VisualBasic
    foreach ($s in $setups | Where-Object { $_.Name -ne $setupName }) {
        [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($s.FullName, 'OnlyErrorDialogs', 'SendToRecycleBin')
        Write-Host "In den Papierkorb: $($s.Name)"
    }
    Write-Host 'FERTIG' -ForegroundColor Green
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
