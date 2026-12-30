RoutedMidi v0.2.11.10 · Build 106 · 2026-12-30 · CLAUDE.md

# RoutedMidi

MIDI-Plugin (VST3 + Standalone, Windows, Reaper) zur Steuerung von Gitarren-Effektgeräten. Erstes Gerät: H&B DNAfx GiT Pro.
Repo: github.com/housi666/RoutedMidi. Gemeinsame Regeln: Repo Claude-Rules, Plugins\CLAUDE.md (Verweis in ..\CLAUDE.md)

## Stand
- Pre-Alpha (Phase 1), aktuell v0.2.11.10 · Build 106. Pause seit 28.11.2026, bis die Kabel da sind; danach zuerst der Reaper-Test mit dem DNAfx.
- Fahrplan, offene Punkte und Ideen stehen in RoadMap.txt: zuerst lesen. Details zu jeder Version in Changelog.txt.
- In Reaper getestet: MIDI kommt im Plugin an, Aufnahme klappt. Test mit dem echten DNAfx steht noch aus.

## Dateien
- RoadMap.txt, Changelog.txt, README.md, Funktionen.txt, Rechtstexte.txt (Text des Fensters Rechtstexte, UTF-8, wird eingebettet)
- Machbarkeitsanalyse.md, Designkonzept.md, Carbon-Theme.md, MidiMap.md, Reaper-Test.md, Testplan-Reaper.txt, Lizenzcheck.md
- CMakeLists.txt: Version, ROUTEDMIDI_PHASE, ROUTEDMIDI_BUILD. Schriften aus ..\Fonts, Logos in Logos\
- build.bat, alte-setups.ps1 (alte Setups in den Papierkorb), veroeffentlichen.ps1 (Release, mit -Probelauf), installer\RoutedMidi.iss, Source\

## Versionsregel (Ausnahme, gilt nur für RoutedMidi)
- Vierstellig vX.Y.Z.R. Jede Änderung: R +1 automatisch.
- Auf Housis Kommando „update“: alles nachführen, Z +1 und R = 0 (z. B. v0.1.3.x → v0.1.4.0). Danach startet Housi build.bat und lädt hoch.
- Ein GitHub-Release pro Build, Tag vX.Y.Z.R, Setup RoutedMidi-Setup-vX.Y.Z.R-BuildN.exe. Releases macht Claude nach Rückfrage bei Housi (Housi, 30.12.2026).

## Wichtig zu wissen
- Ordner „fertig“ enthält Housis Reaper-Projektdatei (.rpp): build.bat darf sie nie löschen,
  nur alte Build-Ergebnisse (vst3, exe, Setup) ersetzen.
- MIDI-Weg: Plugin in Reaper → DAW an Plugin → von Reaper über das Interface (PreSonus StudioLive 16.0.2) zum DNAfx.
  Für den letzten Schritt braucht RoutedMidi keine eigene Funktion.
- DNAfx: MIDI auf Kanal 1, Omni OFF, Sync Clock OFF, kein SysEx (geklärt 22.11.2026).
- Preset-Namen liest das Plugin aus C:\Program Files (x86)\Thomann GmbH\DNAfx GiT Pro\file (.hb-Dateien, nur lesen, nie schreiben).
- Akzent Magenta, Theme Carbon (Gerät „H&B DNAfx GiT Pro“ → Theme „CARBON DNA“). Knopffarben: Kanal Indigo #4b3fd0,
  Übersicht Blau #2a6bff, MIDI IN Violett #9040f0, MIDI OUT Neonpink #ff2d78, Host/Housi Wein #8a1538, Zustand Petrol #1ba3a8,
  Theme Magenta #d01fd0, Tuner Grün #22b04a.
- Display-Schrift Russo One (OFL), sonst Inter. Titel und Icon in der Schrift Hypik (Matt Cole Wilson, frei auch kommerziell, nur Umrisse; Logos\Hypik-Lizenz.txt). „Over There“ ersetzt am 29.11.2026.
- GitHub-Actions-Workflow wartet auf Klärung der Abrechnung.
