# Carbon · Theme-Spezifikation

Erstes Theme für alle Plugins/VSTs von Housi. Erstes Projekt: RoutedMidi.
Quelle der Werte: Shuttered v1.3.0 · Build 31, `Source/ConsoleLookAndFeel.h` (Stand 18.11.2026).

## Grundsatz

Ein Theme besteht aus zwei Teilen:

1. **Carbon-Basis (gleich für alle Projekte):** Hintergrund, Panels, Schrift, Layout-Regeln, Regler- und Schalterstil, Kopfzeile, Fußzeile.
2. **Produktakzent (je Projekt):** eigene Akzentfarben. Laut Regelwerk bleiben diese je Produkt getrennt. Shuttered-Farben werden nicht übernommen.

## 1. Carbon-Basis

### Farben (Dark, Hauptschema)

| Rolle | Hex (ARGB) | Verwendung |
|---|---|---|
| Body oben | `0xff35383e` | Gehäuse-Verlauf oben |
| Body unten | `0xff1a1c1f` | Gehäuse-Verlauf unten |
| Bezel | `0xff050608` | Rahmen |
| Bezel-Kante | `0xff474b52` | Metallkante |
| Screen 1 / 2 | `0xff0e1522` / `0xff070a10` | Anzeige-Verlauf |
| Card 1 / 2 | `0xff162034` / `0xff0c111b` | Karten |
| Card-Linie | `0x12ffffff` | feine Trennlinie |
| Text | `0xffeef1f6` | Haupttext |
| Text gedämpft | `0xff9aa3b2` | Beschriftung, Werte |
| Panel | `0xff26282d` | Abschnittsflächen |
| Panel-Kante | `0xff3b3e45` | Panelrand |
| Silk (Gehäusedruck) | `0xffb8bdc6` | Logo, Beschriftung am Gehäuse |
| Muted | `0xff6b6e7c` | deaktivierte Elemente |

Light-Schema: in `ConsoleLookAndFeel.h` unter `lightPalette()` vorhanden, wird übernommen, sobald Light gebraucht wird.

### Schrift
- **UI:** Inter (Regular, Medium, SemiBold), eingebettet über `BinaryData`. Wie Stagemate.
- **Logo:** Serifenschrift im Stil „SHUTTER“ mit Ornament. Pro Projekt eigenes Logo, gleiche Schriftfamilie und Platzierung.

### Layout-Regeln
- Abschnitte mit Großbuchstaben-Überschrift und farbigem Balken links davor.
- Kopfzeile: Preset-Leiste mit abgerundeten Buttons. Ein Hauptbutton (hier: Übernehmen) ist hervorgehoben.
- Drehregler: Ring mit farbigem Bogen, darunter ein Wertefeld mit Einheit.
- Schalter: Umschalter mit Zustand, aktiv = Akzentfarbe hinterlegt.
- Fußzeile rechts: Produktname, Version, Build (klein, gedämpft).

## 2. Produktakzent (je Projekt)

Shuttered verwendet mehrere Farben als Akzent (Rot, Grün, Violett, Gelb, Cyan). Für Carbon gilt:
- Jedes Projekt wählt **einen** Hauptakzent und höchstens zwei Zusatzfarben.
- Die Akzente sind im Projekt festgelegt, nicht im Theme.
- Shuttered-Farben (z. B. Cyan `0xff4dd4ff`) gelten nur für Shuttered.

### RoutedMidi (Vorschlag, noch nicht freigegeben)
- Hauptakzent: offen, Vorschlag folgt in einem Schritt.
- Die Farbauswahl ist eine Entscheidung von Housi, nicht des Themes.

## 3. Für künftige Projekte

Carbon-Basis wird als eigenes Modul vorgesehen (z. B. `Source/Theme/Carbon.h`), das alle Plugins einbinden. Jedes Projekt liefert nur seinen Produktakzent und sein Logo.

Vorschlag zur Aufnahme ins Regelwerk (Housi entscheidet):
- Themes sind projektübergreifend. Ein neues Theme wird als Spezifikation (diese Datei) angelegt, bevor es umgesetzt wird.
- Akzentfarben sind immer produktspezifisch.

## Entscheidungen (Housi, 19.11.2026)
- Light-Modus: später.
- Modul: Carbon-Modul existiert bereits in Shuttered (`ConsoleLookAndFeel.h`, Theme-Namespace), ist aber noch nicht fertig ausgearbeitet und nicht abgelegt. Nächster Schritt: Modul in Shuttered fertigstellen und ablegen, danach in RoutedMidi einbinden.
- Logo: im Shuttered-Stil.

## Offene Punkte
- Hauptakzent für RoutedMidi
