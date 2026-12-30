// RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pre-Alpha (Phase 1)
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

    inline bool autoUpdateEnabled()
    {
        juce::PropertiesFile p (settingsOptions());
        return p.getBoolValue ("autoUpdate", false);
    }

    inline void setAutoUpdateEnabled (bool enabled)
    {
        juce::PropertiesFile p (settingsOptions());
        p.setValue ("autoUpdate", enabled);
        p.saveIfNeeded();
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
        juce::PropertiesFile p (settingsOptions());
        p.setValue ("device", name);
        p.saveIfNeeded();
    }

    inline void setSelectedTheme (const juce::String& name)
    {
        themeCache() = name;
        juce::PropertiesFile p (settingsOptions());
        p.setValue ("theme", name);
        p.saveIfNeeded();
    }

    // Sperre der LED-Anzeige (Klicks auf die LEDs werden ignoriert)
    inline bool displayLocked()
    {
        juce::PropertiesFile p (settingsOptions());
        return p.getBoolValue ("displayLocked", false);
    }

    inline void setDisplayLocked (bool locked)
    {
        juce::PropertiesFile p (settingsOptions());
        p.setValue ("displayLocked", locked);
        p.saveIfNeeded();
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
        juce::PropertiesFile p (settingsOptions());
        p.setValue ("windowW", w);
        p.setValue ("windowH", h);
        p.saveIfNeeded();
    }
}
