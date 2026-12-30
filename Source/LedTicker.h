// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
// Lauftext fuer die LED-Uebersicht: Schrift 5 x 7 Punkte, Spalten als Bitmuster (Bit 0 = oberste Zeile).
// Die Uebersicht ist 32 Spalten (Bank 0 und Bank 1 nebeneinander) x 8 Zeilen (zwei Gruppen mit je A bis D).
#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace RoutedMidi
{
    inline constexpr float tickerColsPerSecond = 14.0f;     // Lauftempo
    inline constexpr int   tickerWidth = 32;                // Spalten der Uebersicht
    inline constexpr juce::int64 tickerWaveDurationMs = 3000;   // Farbwelle vor jedem neuen Text
    inline constexpr juce::int64 standbyAfterMs = 3 * 60 * 1000;   // 3 Minuten ohne Klick

    inline const char* const tickerTextName    = "ROUTEDMIDI BY BLUEMLIFIGGER HOUSI";
    inline const char* const tickerTextStandby = "DEVICE [ ROUTED MIDI ] SWITCHES TO STANDBY";

    inline const std::vector<juce::String>& tickerGlyph (juce::juce_wchar c)
    {
        static const std::vector<juce::String> blank { "000", "000", "000", "000", "000", "000", "000" };
        switch (c)
        {
            case 'A': { static const std::vector<juce::String> g { "01110","10001","10001","11111","10001","10001","10001" }; return g; }
            case 'B': { static const std::vector<juce::String> g { "11110","10001","10001","11110","10001","10001","11110" }; return g; }
            case 'C': { static const std::vector<juce::String> g { "01110","10001","10000","10000","10000","10001","01110" }; return g; }
            case 'D': { static const std::vector<juce::String> g { "11110","10001","10001","10001","10001","10001","11110" }; return g; }
            case 'E': { static const std::vector<juce::String> g { "11111","10000","10000","11110","10000","10000","11111" }; return g; }
            case 'F': { static const std::vector<juce::String> g { "11111","10000","10000","11110","10000","10000","10000" }; return g; }
            case 'G': { static const std::vector<juce::String> g { "01110","10001","10000","10111","10001","10001","01111" }; return g; }
            case 'H': { static const std::vector<juce::String> g { "10001","10001","10001","11111","10001","10001","10001" }; return g; }
            case 'I': { static const std::vector<juce::String> g { "01110","00100","00100","00100","00100","00100","01110" }; return g; }
            case 'L': { static const std::vector<juce::String> g { "10000","10000","10000","10000","10000","10000","11111" }; return g; }
            case 'M': { static const std::vector<juce::String> g { "10001","11011","10101","10101","10001","10001","10001" }; return g; }
            case 'N': { static const std::vector<juce::String> g { "10001","11001","10101","10011","10001","10001","10001" }; return g; }
            case 'O': { static const std::vector<juce::String> g { "01110","10001","10001","10001","10001","10001","01110" }; return g; }
            case 'R': { static const std::vector<juce::String> g { "11110","10001","10001","11110","10100","10010","10001" }; return g; }
            case 'S': { static const std::vector<juce::String> g { "01111","10000","10000","01110","00001","00001","11110" }; return g; }
            case 'T': { static const std::vector<juce::String> g { "11111","00100","00100","00100","00100","00100","00100" }; return g; }
            case 'U': { static const std::vector<juce::String> g { "10001","10001","10001","10001","10001","10001","01110" }; return g; }
            case 'V': { static const std::vector<juce::String> g { "10001","10001","10001","10001","10001","01010","00100" }; return g; }
            case 'W': { static const std::vector<juce::String> g { "10001","10001","10001","10101","10101","11011","10001" }; return g; }
            case 'Y': { static const std::vector<juce::String> g { "10001","10001","01010","00100","00100","00100","00100" }; return g; }
            case '[': { static const std::vector<juce::String> g { "111","100","100","100","100","100","111" }; return g; }
            case ']': { static const std::vector<juce::String> g { "111","001","001","001","001","001","111" }; return g; }
            default:  return blank;
        }
    }

    // Text -> Spalten (je Zeichen eine Leerspalte Abstand)
    inline std::vector<juce::uint8> tickerColumns (const juce::String& text)
    {
        std::vector<juce::uint8> cols;
        for (auto c : text.toUpperCase())
        {
            const auto& g = tickerGlyph (c);
            for (int x = 0; x < g[0].length(); ++x)
            {
                juce::uint8 bits = 0;
                for (int y = 0; y < 7; ++y)
                    if (g[(size_t) y][x] == '1')
                        bits = (juce::uint8) (bits | (1 << y));
                cols.push_back (bits);
            }
            cols.push_back (0);
        }
        return cols;
    }
}
