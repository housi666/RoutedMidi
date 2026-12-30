// RoutedMidi v0.2.11.6 · Build 102 · 30.12.2026 · Pre-Alpha (Phase 1)
// Preset-Namen des DNAfx GiT Pro: werden aus den .hb-Dateien im Ordner der DNAfx-Software gelesen (nur lesen, nie schreiben).
// Dateiname = Nummer 01-64 + Buchstabe A-D + Name, z. B. "64D CALI NO RV.hb". Das passt zur Anzeige der Plaetze (z. B. 64D).
#pragma once

#include <juce_core/juce_core.h>
#include <map>
#include "Settings.h"

namespace RoutedMidi
{
    // Standardordner der DNAfx-Software (kann in den Einstellungen als "dnaPresetDir" abweichen)
    inline juce::String defaultDnaPresetDir()
    {
        return "C:\\Program Files (x86)\\Thomann GmbH\\DNAfx GiT Pro\\file";
    }

    inline juce::String dnaPresetDir()
    {
        juce::PropertiesFile p (settingsOptions());
        return p.getValue ("dnaPresetDir", defaultDnaPresetDir());
    }

    class DnaPresetNames
    {
    public:
        static DnaPresetNames& get()
        {
            static DnaPresetNames instance;
            return instance;
        }

        // Name zu einem Platz wie "64D" (leer, wenn unbekannt oder Platz leer)
        juce::String nameFor (const juce::String& slot)
        {
            refreshIfStale();
            auto key = slot.toUpperCase();
            if (key.length() == 2)               // "7B" wie in der Anzeige -> "07B" wie im Dateinamen
                key = "0" + key;
            const auto it = names.find (key);
            return it != names.end() ? it->second : juce::String();
        }

        bool folderFound() const { return found; }
        int  count() const       { return (int) names.size(); }

        // Hoechstens alle 10 Sekunden neu einlesen (der Ordner kann sich durch die DNAfx-Software aendern)
        void refreshIfStale()
        {
            const auto now = juce::Time::getMillisecondCounter();
            if (loaded && now - lastLoad < 10000u)
                return;
            load();
        }

    private:
        void load()
        {
            loaded = true;
            lastLoad = juce::Time::getMillisecondCounter();
            names.clear();

            const juce::File dir (dnaPresetDir());
            found = dir.isDirectory();
            if (! found)
                return;

            for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.hb"))
            {
                const auto stem = f.getFileNameWithoutExtension();      // z. B. "64D CALI NO RV"
                if (stem.length() < 4 || ! juce::CharacterFunctions::isDigit (stem[0]) || ! juce::CharacterFunctions::isDigit (stem[1]))
                    continue;
                const auto letter = juce::CharacterFunctions::toUpperCase (stem[2]);
                if (letter < 'A' || letter > 'D')
                    continue;

                const auto name = stem.substring (3).trim();
                if (name.isEmpty())
                    continue;                                          // Namen genau wie in der Datei, auch "Empty"

                names[stem.substring (0, 3).toUpperCase()] = name;
            }
        }

        std::map<juce::String, juce::String> names;
        juce::uint32 lastLoad = 0;
        bool loaded = false, found = false;
    };
}
