RoutedMidi v0.1.0 · Build 4 · 17.11.2026 · Phase 0 (Pre-Alpha) – Machbarkeitsanalyse

Status: Entscheidungsgrundlage. Keine Programmierung. Implementierung erst nach ausdrücklicher Freigabe durch Housi.

Legende: [Fakt] = aus den vorhandenen Projektdaten belegt · [Annahme] = aus Erfahrung/Wissen, noch zu prüfen · [Offen] = Information fehlt · [Entschieden] = von Housi festgelegt

--------------------------------------------------------------------
1. ZUSAMMENFASSUNG DER MACHBARKEIT
--------------------------------------------------------------------

- [Entschieden] RoutedMidi wird als VST3-Plugin und Standalone-App gebaut, nach dem Aufbau von Housi-Shuttered (Windows, Reaper als Hauptziel, Verteilung über GitHub).
- [Entschieden] Die DAW übernimmt die Kommunikation mit dem Gerät. Das Plugin erzeugt MIDI auf der Timeline, die DAW leitet es ans Gerät weiter.
- [Fakt] Erstes Testgerät: DNAfx Git Pro. Weitere Geräte später über Geräteprofile.
- [Fakt] Das Gerät ist laut Housi als Audio-Interface nutzbar (Verbindung vermutlich per USB, noch zu bestätigen, F11).
- [Fakt] Vom Gerät liegen Preset-Zuordnung (PC und Bank), CC-Liste und MIDI-Einstellungen vor (Handbuch Seiten 51–62).
- [Offen] SysEx und Parameter des DNAfx Git Pro sind noch in Klärung (F9, F10). Ohne sie gibt es keine Parametersteuerung und kein Gerätefeedback.
- [Annahme] Die Kernfunktionen (MIDI-Ausgabe aus dem Plugin, Timeline- und Tempo-Sync über die DAW, Zustandsspeicherung im Projekt) sind technisch machbar und Standard in Audio-Plugin-Frameworks.

Einordnung:
- Technisch möglich: Erzeugen und Bearbeiten von MIDI-Noten, Program Changes und CCs auf der Timeline, Piano Roll, Controller-Ansicht, Tempo-Sync, Speicherung des Plugin-Zustands, Geräteprofile als Datendateien.
- Eingeschränkt möglich: gerätespezifische Parameter (abhängig von SysEx und Parameterdaten, F9/F10), Anzeige des Gerätezustands (nur wenn das Gerät Rückmeldungen sendet, aktuell nicht belegt).
- Nicht sinnvoll im ersten Schritt: eigene Gerätekommunikation im Plugin, vollständige DAW-Projektverwaltung, Unterstützung vieler Geräte gleichzeitig, dynamische Visual FX Chain.

--------------------------------------------------------------------
2. VORHANDENE DATEN
--------------------------------------------------------------------

- [Fakt] Aufgabenbeschreibung „RoutedMidi – Machbarkeitsanalyse und Entwicklungsplanung“.
- [Fakt] Handbuch DNAfx GiT Pro, Auszug Seiten 51–62 (Datei MidiMap_DNA.pdf). Enthält:
  - Preset-Zuordnung: Bank 0 umfasst PC 0–127 (Presets 1A bis 32D), Bank 1 umfasst PC 0–127 (Presets 33A bis 64D). Je PC-Nummer vier Presets (A–D).
  - CC-Liste: Effektblöcke ein/aus (CC10–CC20), Footswitches A–D (CC21–24), Tap Tempo (CC25), Looper (CC26), Tuner (CC27), REC/DUB (CC28), Play/Stop/Clear (CC46–48), Rhythmus (CC49–50), Pedale (CC51–53), Bank-Wahl (CC0).
  - MIDI-Einstellungen: Kanal Standard 1, OMNI Standard aus, MIDI-Clock-Sync für Ein- und Ausgang einstellbar.
- [Offen] Kein SysEx und keine Rückmeldung vom Gerät in diesem Auszug. Parameterwerte (z. B. Amp, Delay, Reverb) nicht enthalten.
- [Offen] Schaltschwelle der ON/OFF-CCs (0–127) nicht dokumentiert. Wird nicht angenommen.

--------------------------------------------------------------------
3. TECHNISCHE MACHBARKEIT
--------------------------------------------------------------------

3.1 Framework und Sprache
- [Annahme] JUCE (C++) ist die naheliegende Wahl: erzeugt VST3 und Standalone aus einer Codebasis, Windows-Unterstützung ausgereift. Das deckt sich mit dem Aufbau von Shuttered (Prüfung der Lizenz offen, F2).
- [Offen] Bevorzugte Sprache bestätigen (F2).

3.2 Plugin-Formate
- VST3: [Annahme] Hauptformat, von Reaper gut unterstützt, MIDI-Ausgabe möglich.
- Standalone: [Annahme] Eigenständige App. Für den MVP nachrangig, da die DAW die Gerätekommunikation übernimmt (F4 entschieden).
- Weitere Formate (CLAP, AU): später optional.

3.3 DAW-Kompatibilität
- Reaper: [Annahme] Hauptziel, MIDI- und Transportinformationen verfügbar.
- Andere DAWs: [Annahme] VST3 läuft, Verhalten bei MIDI-Ausgabe und Transport kann abweichen. Erst nach Reaper-Stabilisierung testen.

3.4 MIDI-Ausgabe aus dem Plugin
- [Annahme] VST3-Plugins können MIDI empfangen und ausgeben. Program Changes, CCs und Noten lassen sich auf der Timeline erzeugen.
- [Entschieden] Das Plugin spricht nicht direkt mit dem MIDI-Port des Geräts. Die DAW leitet die Events weiter. Dadurch entfällt eine eigene Port-Verwaltung im MVP.

3.5 Timeline- und Tempo-Sync
- [Annahme] VST3 stellt Transportinformationen (Tempo, Position, Play/Stop) bereit. Das Plugin kann damit taktbezogene Events setzen.
- [Fakt] Das Gerät kann laut Handbuch per MIDI-Clock synchronisiert werden. Die DAW sendet den Takt, das Plugin muss ihn nicht selbst übertragen.

3.6 Echtzeitfähigkeit
- [Annahme] Reine MIDI-Verarbeitung ist leichtgewichtig und blockiert den Audio-Thread nicht.
- Hinweis: Die Antwortzeit des Geräts bleibt unbekannt, solange keine Rückmeldungen dokumentiert sind.

3.7 Speicherung von Zuständen
- [Annahme] Plugin-Zustand (Presets, Geräteprofil-Auswahl, Einstellungen) wird über den Host im DAW-Projekt gespeichert (getStateInformation/setStateInformation).
- [Annahme] Geräteprofile als eigene Dateien; im Projekt nur Referenz und Werte.

3.8 Integration DNAfx Git Pro
- [Fakt] Ein Geräteprofil mit Presets (PC und Bank) und CC-Liste ist aus dem Handbuch erstellbar.
- [Offen] Parametersteuerung und Gerätefeedback hängen an SysEx und Parameterdaten (F9, F10). Bis dahin keine Werte schätzen.

3.9 Visual FX Chain
- [Annahme] Statische Darstellung der Effektkette aus dem Geräteprofil ist unproblematisch.
- [Offen] Dynamische Anzeige setzt Gerätefeedback voraus, das im Handbuch nicht belegt ist (F7).

3.10 Technische Grenzen und Workarounds
- Ohne Gerätefeedback kein Abgleich des Gerätezustands mit dem Plugin. Workaround: Anzeige basiert auf dem, was das Plugin gesendet hat, nicht auf dem Gerätestatus.
- Unterschiedliche MIDI-Implementierungen anderer Geräte: Workaround Geräteprofile als Datendateien, kein Code pro Gerät.

--------------------------------------------------------------------
4. EMPFOHLENE ARCHITEKTUR (Vorschlag)
--------------------------------------------------------------------

Schichten:
1. Core: MIDI-Event-Modell (PC, CC, Noten), Zeitbezug, Zustand. Ohne UI, ohne Host-Bindung.
2. Host-Adapter: VST3-Wrapper (JUCE), Transport-Abfrage, MIDI-Ausgabe.
3. Geräteprofile: Datendateien pro Gerät (Presets, PC/Bank, CCs, MIDI-Settings; später Parameter und SysEx, sobald belegt).
4. UI: Piano Roll, Controller-Ansicht, Visual FX Chain (Anzeige), Changelog-Ansicht.
5. Standalone (später): gleiche UI und Core, zusätzlich eigene MIDI- und Audio-Geräteauswahl. Erst mit eigener Gerätekommunikation nötig.

Grundsatz: Core und Profile kennen keine Hostdetails. Neue Geräte = neues Profil, kein Codeeingriff.

--------------------------------------------------------------------
5. FUNKTIONSÜBERSICHT
--------------------------------------------------------------------

Siehe Datei „Funktionen.txt“. Die Funktionen für Standalone und Gerätekommunikation sind dort zu überprüfen, da sich die Architektur geändert hat.

--------------------------------------------------------------------
6. PRIORISIERTE AUFGABENLISTE
--------------------------------------------------------------------

Siehe „Nötige Änderungen.txt“ (Wichtig/Mittel/Optional) und „Zukünftige Features.txt“.

--------------------------------------------------------------------
7. SCHRITT-FÜR-SCHRITT-ENTWICKLUNGSPLAN
--------------------------------------------------------------------

Siehe „Roadmap.txt“.

--------------------------------------------------------------------
8. TECHNISCHE RISIKEN UND OFFENE FRAGEN
--------------------------------------------------------------------

Risiken:
- R1 Parameter und SysEx fehlen (mittel): Parametersteuerung und Gerätefeedback nicht möglich, bis die Daten da sind. Massnahme: Profil zunächst auf Presets und CCs beschränken (F9, F10).
- R2 Standalone-Gerätekommunikation (mittel, später): Treiber- und Portfragen unter Windows. Massnahme: erst nach dem MVP angehen.
- R3 Hostunterschiede (mittel): VST3-Verhalten variiert bei MIDI-Ausgabe und Transport. Massnahme: Reaper als Referenz.
- R4 Umfang Piano Roll (hoch): Schnell zu gross. Massnahme: MVP auf Grundfunktionen begrenzen.
- R5 Lizenz JUCE (niedrig bis mittel): Kostenlose Verteilung über GitHub, Lizenz vor Phase 1 prüfen (F2).
- R6 Zwei Ausprägungen (VST3 + Standalone) doppelter Aufwand (mittel): Gemeinsamer Core reduziert das Risiko.
- R7 Gerät ohne Rückmeldung (mittel): Der Gerätezustand ist für das Plugin nicht sichtbar. Massnahme: Anzeige ehrlich als „gesendet“ kennzeichnen.

Offene Fragen (siehe „Nötige Änderungen.txt“):
- F1 Gerätedaten: SysEx und Parameter (F9, F10)
- F2 Framework und Lizenz (JUCE)
- F3 MVP-Umfang
- F5 Zielsysteme
- F6 Ordner- und Produktname
- F7 Visual FX Chain: nur Anzeige?
- F8 Verteilung und Spendenlink
- F11 Gerät als Audio-Interface (USB) bestätigen
- F13 Aussehen und Akzentfarbe (Design, später)

--------------------------------------------------------------------
9. MVP-VORSCHLAG
--------------------------------------------------------------------

Ziel: Erste lauffähige VST3-Version, die in Reaper MIDI für das DNAfx Git Pro auf der Timeline erzeugt.

Enthalten:
- VST3-Plugin mit MIDI-Ausgabe (PC, CC, Noten) und Transport-Sync (Reaper)
- Geräteprofil DNAfx Git Pro mit Presets (PC/Bank) und CC-Liste
- Einfache Piano Roll (Noten setzen, verschieben, löschen, Länge, Velocity)
- Controller-Ansicht (Grundfunktion)
- Plugin-Zustand speichern und laden
- Changelog-Ansicht in der Anwendung

Nicht enthalten: Standalone-App (später), Parametersteuerung und Gerätefeedback (bis SysEx und Parameter geklärt sind), erweiterte Visual FX Chain, weitere Geräte, andere DAWs.

--------------------------------------------------------------------
10. GESCHÄTZTER AUFWAND JE PHASE
--------------------------------------------------------------------

Grobe Schätzung. Nur Richtwerte.

- Phase 0 (Machbarkeit, Projektgerüst): 1–2 Tage [Annahme]
- Phase 1 (Core + VST3-Grundgerüst, Reaper-Test): 1–2 Wochen [Annahme]
- Phase 2 (Piano Roll Grundfunktion): 2–4 Wochen [Annahme]
- Phase 3 (Geräteprofil mit Presets und CCs): 1–2 Wochen [Annahme]
- Phase 4 (Controller-Ansicht und Plugin-Zustand): 1–2 Wochen [Annahme]
- Phase 5 (Parameter und Gerätefeedback, nach Klärung von SysEx und Parametern): 2–3 Wochen [Annahme]
- Phase 6 (Standalone-App, Aufbau wie Shuttered): 2–3 Wochen [Annahme]
- Phase 7 (Visual FX Chain, Presets, Feinschliff): 2–3 Wochen [Annahme]
- MVP (Phasen 0–4): ca. 2–3 Monate in Teilzeit [Annahme]
