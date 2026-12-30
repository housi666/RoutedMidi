// RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pre-Alpha (Phase 1)
// Texte mit Umlauten (ä ö ü Ä Ö Ü): UTF-8 als Escape schreiben und mit de() einpacken, z. B. de ("GER\xc3\x84T").
// So sind die Texte unabhängig vom Zeichensatz der Quelldatei und des Compilers.
// Hinter einem Escape darf kein Hex-Zeichen (0-9, A-F) folgen, sonst die Literale trennen: "\xc3\x9c" "BERSICHT".
// Schweizer Schreibweise: kein ß (Grösse, gross, schliessen).
#pragma once

#include <juce_core/juce_core.h>

namespace RoutedMidi
{
    inline juce::String de (const char* utf8) { return juce::String::fromUTF8 (utf8); }
}
