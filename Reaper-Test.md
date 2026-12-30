# RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pruefablauf in Reaper (MIDI lesen und senden)

Vorbereitung: Plugin installiert, in Reaper unter Einstellungen > Plug-ins > VST neu gesucht ("neue/geaenderte Plugins suchen").

## 1. Lesen (MIDI IN)
1. Neue Spur, RoutedMidi als FX einfuegen (Effekte > VST3 > RoutedMidi).
2. Spur scharf schalten, Eingang = MIDI-Tastatur, Monitoring ein. Taste spielen.
3. Erwartet: "MIDI IN (n)" zaehlt hoch und zeigt die letzte Nachricht (Note on / Note off, CC, Program Change).
4. Alternativ: MIDI-Item auf der Spur abspielen, gleiches Ergebnis.

## 2. Durchreichen
1. Hinter RoutedMidi einen Synth einfuegen.
2. Taste spielen: Synth klingt, "MIDI OUT" zaehlt mit.

## 3. Senden (LED-Knoepfe)
1. Eine LED anklicken (jede der 2 x 128 LEDs ist ein Knopf, Bank 0 links, Bank 1 rechts).
2. Erwartet: die LED leuchtet kurz gruen, das Display zeigt den Preset-Namen, "MIDI OUT" zeigt Note On auf Kanal 1 mit der LED-Nummer (0-127), rund 0,1 s spaeter Note Off.
3. Mit dem DNAfx: pruefen, ob das Preset umschaltet. Notennummer und Kanal sind Annahmen (Note = LED-Nummer, Kanal 1).

## 4. Standalone an Reaper (ohne Kabel)
Ziel: MIDI der Standalone-App kommt in Reaper an. Dafuer ist ein virtueller MIDI-Port noetig (Zwischenprogramm), Reaper-Eingang = dieser Port. Vorgehen wird beim Test festgelegt.

## 5. Standalone
RoutedMidi.exe: Optionen (Zahnrad im Fenster) > MIDI-Ein- und Ausgang waehlen, Test wie oben.

## Wenn etwas nicht geht
- Nichts bei MIDI IN: Eingang/Monitoring der Spur pruefen; FX-Fenster > "Pin-Verbindungen" der Spur.
- OUT zaehlt, Geraet reagiert nicht: Spur-Hardwareausgang und MIDI-Kanal pruefen.
- Screenshot der Anzeige schicken.
