# RoutedMidi v0.2.11.10 · Build 106 · 2026-12-30 · Alte Setups in den Papierkorb (Regel P60)
# Legt RoutedMidi-Setup-*.exe aus "fertig" in den Papierkorb, sonst nichts (keine .rpp, keine Unterordner).
# Aufgerufen von build.bat und veroeffentlichen.ps1. Geht es nicht, bleibt die Datei liegen und wird gemeldet.
# Es wird nie endgültig gelöscht. Code 0 = alles erledigt, 1 = etwas blieb liegen.
param(
    [string] $Ordner = "$PSScriptRoot\fertig",
    [string] $Behalten = ''          # Name des Setups, das bleiben soll
)
$ErrorActionPreference = 'Stop'

# Windows löscht endgültig, wenn der Papierkorb aus oder zu klein ist. Darum vorher prüfen.
function Get-PapierkorbProblem([IO.FileInfo] $Datei) {
    $laufwerk = New-Object IO.DriveInfo $Datei.FullName.Substring(0, 1)
    if ($laufwerk.DriveType -ne 'Fixed') { return 'Laufwerk ohne Papierkorb' }

    foreach ($wurzel in 'HKCU:', 'HKLM:') {
        $regel = Get-ItemProperty "$wurzel\Software\Microsoft\Windows\CurrentVersion\Policies\Explorer" -ErrorAction SilentlyContinue
        if ($regel -and $regel.NoRecycleFiles -eq 1) { return 'Papierkorb ist abgeschaltet' }
    }

    $volume = (Get-Volume -DriveLetter $laufwerk.Name.Substring(0, 1)).UniqueId
    if ($volume -notmatch '\{[0-9a-fA-F-]+\}') { return 'Einstellung des Papierkorbs nicht lesbar' }
    $korb = Get-ItemProperty "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\BitBucket\Volume\$($Matches[0])" -ErrorAction SilentlyContinue
    if ($korb -and $korb.NukeOnDelete -eq 1) { return 'Papierkorb ist abgeschaltet' }
    if ($korb -and $null -ne $korb.MaxCapacity -and $Datei.Length -ge [long] $korb.MaxCapacity * 1MB) { return 'Papierkorb ist zu klein' }

    try { [IO.File]::Open($Datei.FullName, 'Open', 'ReadWrite', 'None').Close() }
    catch { return 'Datei ist gesperrt' }
}

$liegen = 0
try {
    Add-Type -AssemblyName Microsoft.VisualBasic
    $setups = @(Get-ChildItem -LiteralPath $Ordner -Filter 'RoutedMidi-Setup-*.exe' -File | Where-Object { $_.Name -ne $Behalten })
    foreach ($s in $setups) {
        try {
            $problem = Get-PapierkorbProblem $s
            if ($problem) { throw $problem }
            [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($s.FullName, 'OnlyErrorDialogs', 'SendToRecycleBin')
            if (Test-Path -LiteralPath $s.FullName) { throw 'Datei ist noch da' }
            Write-Host "In den Papierkorb: $($s.Name)"
        }
        catch {
            $liegen++
            Write-Host "Hinweis: $($s.Name) bleibt liegen ($($_.Exception.Message))"
        }
    }
}
catch {
    $liegen++
    Write-Host "Hinweis: Alte Setups bleiben liegen ($($_.Exception.Message))"
}
if ($liegen) { exit 1 }
exit 0