RoutedMidi v0.1.0 · Build 8 · 17.11.2026 13:58 · Phase 0 (Pre-Alpha) – Designkonzept (Entwurf)

Status: Entwurf zur Besprechung. Nichts davon ist freigegeben. Akzentfarbe ist offen (F13).
Quelle: Projekt Housi-Shuttered auf dem Desktop (Source/ConsoleLookAndFeel.h, Resources/Fonts), Stand 17.11.2026.

Legende: [Shuttered] = aus dem Quellcode von Housi-Shuttered übernommen · [Regelwerk] = aus My Working Standards · [Vorschlag] = neu für RoutedMidi, zur Entscheidung

--------------------------------------------------------------------
1. GRUNDPRINZIP
--------------------------------------------------------------------

- [Regelwerk] Neue Produkte übernehmen den Stil bestehender Produkte.
- [Regelwerk] Akzentfarben bleiben je Produkt getrennt, keine Einheitsfarbe.
- [Vorschlag] Also: Struktur, Schrift, Farbsystem und Modi wie Shuttered. Akzentfarbe eigenständig.

--------------------------------------------------------------------
2. SCHRIFT
--------------------------------------------------------------------

- [Shuttered] Inter, eingebettet in drei Schnitten: Regular, Medium, SemiBold.
- [Regelwerk] Inter in Regular, Medium und SemiBold, Stagemate bis 700.
- [Vorschlag] Gleiche drei Schnitte, eingebettet über BinaryData wie bei Shuttered. Die Inter-Lizenz (OFL) liegt bei Shuttered bereits bei (Resources/Fonts/Inter-OFL-Lizenz.txt).

--------------------------------------------------------------------
3. FARBSYSTEM
--------------------------------------------------------------------

3.1 Basisfarben (Shuttered, Dunkelmodus)
- [Shuttered] Hintergrund Bildschirm: #0b0f17
- [Shuttered] Karten: #131a26, Kartenlinie: weiss 8 % Deckkraft
- [Shuttered] Bedienfeld: #26282d, Rand: #3b3e45
- [Shuttered] Text: #eef1f6, gedämpfter Text: #9aa3b2, Silber: #b8bdc6

3.2 Statusfarben (Shuttered)
- [Shuttered] Gelb #ffd23a (Hervorhebung, Zweitfarbe)
- [Shuttered] Grün #3dff7a (aktiv, bestätigt)
- [Shuttered] Rot #ff4a4a (Fehler, Warnung)
- [Shuttered] Violett #b466ff (zusätzlicher Akzent)
- [Shuttered] Cyan #4dd4ff (Akzent von Shuttered)

3.3 Neutralfarben gemeinsam (Regelwerk)
- [Regelwerk] #6b6e7b, #e4e4ea, #fafafb

3.4 Hell- und Dunkelmodus
- [Shuttered] Drei Modi: Auto (folgt Windows), Hell, Dunkel. Die Wahl wird in den Einstellungen gespeichert.
- [Shuttered] Hell: Hintergrund #e7e9ed bis #c3c7cd (Verlauf), Karten #ffffff, Text #1b1c22.
- [Vorschlag] Gleiche Palette-Struktur übernehmen, damit beide Produkte im selben Code-Muster laufen.

--------------------------------------------------------------------
4. AKZENTFARBE (OFFEN, F13)
--------------------------------------------------------------------

Die Akzentfarbe ist der sichtbare Unterschied zwischen den Produkten. Sie darf nicht Shuttered-Cyan sein, da Akzente je Produkt getrennt bleiben sollen.

Vorschläge aus der bestehenden Palette (keine neuen Farben nötig):
- [Vorschlag A] Violett #b466ff: passt zu „Routing“ und „Verbindung“, ist in Shuttered schon vorhanden, aber nicht als Hauptakzent verwendet.
- [Vorschlag B] Grün #3dff7a: wirkt wie „Signal/aktiv“, passt zum MIDI-Gedanken, ist aber in Shuttered als Status belegt.
- [Vorschlag C] Eigene Farbe, z. B. orange (noch nicht bestimmt).

Entscheidung liegt bei Housi (siehe Entscheidung zu F13 in „RoadMap.txt“).

--------------------------------------------------------------------
5. BAUSTEINE (Komponenten)
--------------------------------------------------------------------

- [Shuttered] Karten (Card) mit feiner Linie, Panels mit Rand, Bedienelemente im Konsolen-Stil (Klasse ConsoleLookAndFeel)
- [Shuttered] Hinweis-Tooltips in eigener Farbe (tooltip-Palette)
- [Shuttered] Eigene Mauszeiger (Resources/Cursors)
- [Vorschlag] Für RoutedMidi zusätzlich:
  - Piano Roll: Noten nach Tonhöhe farbig (Regenbogen wie in Shuttered, ConsoleColours::rainbow), damit Töne auf einen Blick unterscheidbar sind.
  - Preset-Raster: 8 Spalten × 8 Zeilen für PC 0–127 mit Bank-Umschalter (Bank 0 / Bank 1), Anzeige A bis D je Nummer. Passt zur Preset-Zuordnung aus dem Handbuch.
  - Controller-Ansicht: CC-Werte als Kurven, ON/OFF-CCs als Schalter (Farbe Akzent bei AN).
  - Status-Zeile: zeigt, welche Events das Plugin zuletzt gesendet hat (kein Gerätestatus, da nicht belegt).

--------------------------------------------------------------------
6. LAYOUT (Vorschlag)
--------------------------------------------------------------------

- [Vorschlag] Oben: Titelzeile mit Version und Build, Hell/Dunkel-Umschalter, Menü.
- [Vorschlag] Links: Geräteprofil und Preset-Raster.
- [Vorschlag] Mitte: Piano Roll.
- [Vorschlag] Unten: Controller-Ansicht und Status-Zeile.
- [Offen] Layoutraster und Abstände: nach Regelwerk später auswerten („Noch offen“).

--------------------------------------------------------------------
7. OFFENE PUNKTE
--------------------------------------------------------------------

- F13 Akzentfarbe festlegen (Vorschläge A bis C)
- Layoutraster und Abstände (Regelwerk, später)
- Ob Shuttered-Fenstermodi und Anleitung übernommen werden (Regelwerk: als To-do vermerkt)
- Sprache der Oberfläche: Deutsch zuerst, Englisch später (Regelwerk)
