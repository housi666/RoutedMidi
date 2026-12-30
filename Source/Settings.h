// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
// Einstellungen (Datei im Benutzerprofil). Automatische Updates sind standardmaessig AUS.
#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_graphics/juce_graphics.h>

namespace RoutedMidi
{
    inline juce::PropertiesFile::Options settingsOptions()
    {
        juce::PropertiesFile::Options o;
        o.applicationName     = "RoutedMidi";
        o.filenameSuffix      = ".settings";
        o.folderName          = "RoutedMidi";
        o.osxLibrarySubFolder = "Application Support";
        o.storageFormat       = juce::PropertiesFile::storeAsXML;
        return o;
    }

    // Die Standalone-App von JUCE haelt eine eigene Kopie derselben Datei im Speicher und schreibt sie beim Beenden zurueck.
    // Darum muss dort ueber diese Kopie gespeichert werden, sonst gehen Aenderungen verloren (bis v0.2.11.10).
    // PluginEditor.cpp traegt die Funktion ein. Im Plugin liefert sie nullptr.
    using SharedSettings = juce::PropertiesFile* (*)();
    inline SharedSettings& sharedSettings()
    {
        static SharedSettings f = nullptr;
        return f;
    }

    // Einstellungen aendern und sofort speichern (immer hierueber, nie direkt in eine eigene PropertiesFile)
    template <typename Change>
    void writeSettings (Change&& change)
    {
        if (auto get = sharedSettings())
        {
            if (auto* shared = get())
            {
                change (*shared);
                shared->saveIfNeeded();
                return;
            }
        }

        juce::PropertiesFile p (settingsOptions());
        change (p);
        p.saveIfNeeded();
    }

    inline bool autoUpdateEnabled()
    {
        juce::PropertiesFile p (settingsOptions());
        return p.getBoolValue ("autoUpdate", false);
    }

    inline void setAutoUpdateEnabled (bool enabled)
    {
        writeSettings ([&] (juce::PropertiesFile& p) { p.setValue ("autoUpdate", enabled); });
    }

    // Geraet und Theme (Auswahl ueber ChoiceWindow.h). Im Moment gibt es nur das Geraet H&B DNAfx GiT Pro mit dem Theme CARBON DNA.
    // Die Werte werden im Speicher gehalten, damit das Hauptfenster sie ohne Dateizugriff anzeigen kann.
    inline juce::String dnafxName()     { return "H&B DNAfx GiT Pro"; }
    inline juce::String carbonDnaName() { return "CARBON DNA"; }

    inline juce::String& deviceCache()
    {
        static juce::String value;
        static bool loaded = false;
        if (! loaded)
        {
            loaded = true;
            juce::PropertiesFile p (settingsOptions());
            value = p.getValue ("device", dnafxName());
        }
        return value;
    }

    inline juce::String& themeCache()
    {
        static juce::String value;
        static bool loaded = false;
        if (! loaded)
        {
            loaded = true;
            juce::PropertiesFile p (settingsOptions());
            value = p.getValue ("theme", carbonDnaName());
            if (value == "Carbon")                 // Name aus aelteren Versionen
                value = carbonDnaName();
        }
        return value;
    }

    inline juce::String selectedDevice() { return deviceCache(); }
    inline juce::String selectedTheme()  { return themeCache(); }

    inline void setSelectedDevice (const juce::String& name)
    {
        deviceCache() = name;
        writeSettings ([&] (juce::PropertiesFile& p) { p.setValue ("device", name); });
    }

    inline void setSelectedTheme (const juce::String& name)
    {
        themeCache() = name;
        writeSettings ([&] (juce::PropertiesFile& p) { p.setValue ("theme", name); });
    }

    // Sperre der LED-Anzeige (Klicks auf die LEDs werden ignoriert)
    inline bool displayLocked()
    {
        juce::PropertiesFile p (settingsOptions());
        return p.getBoolValue ("displayLocked", false);
    }

    inline void setDisplayLocked (bool locked)
    {
        writeSettings ([&] (juce::PropertiesFile& p) { p.setValue ("displayLocked", locked); });
    }

    // Fenstergroesse des Plugins (Mausrad-Zoom, Ziehen an der Ecke), bleibt ueber Neustarts erhalten
    inline juce::Point<int> savedWindowSize()
    {
        juce::PropertiesFile p (settingsOptions());
        return { juce::jlimit (420, 4096, p.getIntValue ("windowW", 1180)),
                 juce::jlimit (320, 1600, p.getIntValue ("windowH", 680)) };
    }

    inline void setSavedWindowSize (int w, int h)
    {
        writeSettings ([&] (juce::PropertiesFile& p)
        {
            p.setValue ("windowW", w);
            p.setValue ("windowH", h);
        });
    }
}
