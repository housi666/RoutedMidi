<!-- RoutedMidi v0.1.0 · Build 24 · 19.11.2026 · Pre-Alpha (Phase 1) -->
# MIDI-Zuordnung DNAfx GiT Pro

Quelle: Handbuch S. 53–62 (MidiMap_DNA.pdf), so im Code (`Source/MidiModel.h`). Am Gerät noch nicht getestet.

## Senden eines Presets
| Schritt | Nachricht | Wert |
|---|---|---|
| 1 | CC 0 (Bank) | 0 = Presets 1A–32D, 1 = Presets 33A–64D |
| 2 | Program Change | 0–127 |

Beide Nachrichten gehen im selben Sample raus, auf dem gewählten Kanal (1–16).

## Weitere Steuerbefehle (definiert, noch nicht verwendet)
| Funktion | CC |
|---|---|
| Tap Tempo | 25 |
| Play | 46 |
| Stop | 47 |

## Program Change zu Preset
Pro Nummer vier Presets (A, B, C, D in dieser Reihenfolge).

| Nummer | PC (A–D) | Bank 0 | Bank 1 |
|---|---|---|---|
| 1 | 0–3 | 1A–1D | 33A–33D |
| 2 | 4–7 | 2A–2D | 34A–34D |
| 3 | 8–11 | 3A–3D | 35A–35D |
| 4 | 12–15 | 4A–4D | 36A–36D |
| 5 | 16–19 | 5A–5D | 37A–37D |
| 6 | 20–23 | 6A–6D | 38A–38D |
| 7 | 24–27 | 7A–7D | 39A–39D |
| 8 | 28–31 | 8A–8D | 40A–40D |
| 9 | 32–35 | 9A–9D | 41A–41D |
| 10 | 36–39 | 10A–10D | 42A–42D |
| 11 | 40–43 | 11A–11D | 43A–43D |
| 12 | 44–47 | 12A–12D | 44A–44D |
| 13 | 48–51 | 13A–13D | 45A–45D |
| 14 | 52–55 | 14A–14D | 46A–46D |
| 15 | 56–59 | 15A–15D | 47A–47D |
| 16 | 60–63 | 16A–16D | 48A–48D |
| 17 | 64–67 | 17A–17D | 49A–49D |
| 18 | 68–71 | 18A–18D | 50A–50D |
| 19 | 72–75 | 19A–19D | 51A–51D |
| 20 | 76–79 | 20A–20D | 52A–52D |
| 21 | 80–83 | 21A–21D | 53A–53D |
| 22 | 84–87 | 22A–22D | 54A–54D |
| 23 | 88–91 | 23A–23D | 55A–55D |
| 24 | 92–95 | 24A–24D | 56A–56D |
| 25 | 96–99 | 25A–25D | 57A–57D |
| 26 | 100–103 | 26A–26D | 58A–58D |
| 27 | 104–107 | 27A–27D | 59A–59D |
| 28 | 108–111 | 28A–28D | 60A–60D |
| 29 | 112–115 | 29A–29D | 61A–61D |
| 30 | 116–119 | 30A–30D | 62A–62D |
| 31 | 120–123 | 31A–31D | 63A–63D |
| 32 | 124–127 | 32A–32D | 64A–64D |

Beispiel: Preset 5C = Bank 0, PC 18. Preset 40B = Bank 1, PC 29.
