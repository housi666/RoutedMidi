// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
// Presets: Namen fuer die Preset-Plaetze des Geraets (Bank + LED, z. B. 7B). Ein Eintrag = Platz + Name.
// Ohne Eintrag heisst ein Platz "unbenannt". Fenster zur Wahl und Verwaltung: Klick auf die Hauptflaeche waehlt
// den Platz (magenta umrandet), kleine Display-Knoepfe duplizieren oder loeschen den Eintrag.
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <functional>
#include <memory>
#include <vector>
#include "Settings.h"
#include "DnaPresetNames.h"
#include "MidiModel.h"
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace RoutedMidi
{
    struct PresetEntry
    {
        int bank = 0, led = 0;
        juce::String name;
        juce::String device;   // Geraet, zu dem das Preset gehoert (z. B. H&B DNAfx GiT Pro)
        int slot() const { return bank * 128 + led; }
    };

    // Gemeinsame Liste der Presets (Hauptthread). Wird in der Einstellungsdatei gespeichert.
    class PresetStore
    {
    public:
        static PresetStore& get()
        {
            static PresetStore store;
            return store;
        }

        static juce::String defaultName() { return "unbenannt"; }

        // Nur die Presets des aktuell gewaehlten Geraets (Display GERAET oben links)
        std::vector<PresetEntry> entries() const
        {
            std::vector<PresetEntry> out;
            const auto dev = selectedDevice();
            for (const auto& e : list)
                if (e.device == dev)
                    out.push_back (e);
            return out;
        }
        int version() const { return changeCount; }

        const PresetEntry* find (int bank, int led) const
        {
            const auto dev = selectedDevice();
            for (const auto& e : list)
                if (e.bank == bank && e.led == led && e.device == dev)
                    return &e;
            return nullptr;
        }

        juce::String nameFor (int bank, int led) const
        {
            if (auto* e = find (bank, led))
                return e->name;
            return defaultName();
        }

        // Name setzen; leerer Name entfernt den Eintrag
        void setName (int bank, int led, const juce::String& name)
        {
            const auto n = name.trim();
            if (n.isEmpty())
            {
                remove (bank, led);
                return;
            }
            const auto dev = selectedDevice();
            for (auto& e : list)
                if (e.bank == bank && e.led == led && e.device == dev)
                {
                    e.name = n;
                    changed();
                    return;
                }
            list.push_back ({ bank, led, n, dev });
            changed();
        }

        // Kopie auf den naechsten freien Platz nach (bank, led); liefert den neuen Platz oder -1
        int duplicate (int bank, int led)
        {
            auto* src = find (bank, led);
            if (src == nullptr)
                return -1;
            const auto name = src->name;
            const int slot = nextFreeSlot (bank * 128 + led);
            if (slot < 0)
                return -1;
            list.push_back ({ slot / 128, slot % 128, name, selectedDevice() });
            changed();
            return slot;
        }

        // Neuer Eintrag "unbenannt" auf dem ersten freien Platz ab (bank, led); liefert den Platz oder -1
        int addNew (int bank, int led)
        {
            const int start = bank * 128 + led;
            const int slot = find (bank, led) == nullptr ? start : nextFreeSlot (start);
            if (slot < 0)
                return -1;
            auto name = defaultName();
            if (selectedDevice() == dnafxName())
            {
                const auto dna = DnaPresetNames::get().nameFor (presetName (slot / 128, slot % 128));
                if (dna.isNotEmpty())
                    name = dna;                                        // Name genau wie in der DNAfx-Datei
            }
            list.push_back ({ slot / 128, slot % 128, name, selectedDevice() });
            changed();
            return slot;
        }

        void remove (int bank, int led)
        {
            const auto before = list.size();
            const auto dev = selectedDevice();
            list.erase (std::remove_if (list.begin(), list.end(),
                                        [=] (const PresetEntry& e) { return e.bank == bank && e.led == led && e.device == dev; }),
                        list.end());
            if (list.size() != before)
                changed();
        }

    private:
        PresetStore() { load(); }

        int nextFreeSlot (int from) const
        {
            for (int i = 1; i <= 256; ++i)
            {
                const int s = (from + i) % 256;
                if (find (s / 128, s % 128) == nullptr)
                    return s;
            }
            return -1;
        }

        void changed()
        {
            std::sort (list.begin(), list.end(), [] (const PresetEntry& a, const PresetEntry& b)
                       { return a.device == b.device ? a.slot() < b.slot() : a.device < b.device; });
            ++changeCount;
            save();
        }

        // Eigene Datei, getrennt von den Einstellungen: %APPDATA%\\RoutedMidi\\Presets.xml. Updates und Installer fassen sie nicht an.
        static juce::File presetsFile()
        {
            return settingsOptions().getDefaultFile().getParentDirectory().getChildFile ("Presets.xml");
        }

        void load()
        {
            const auto f = presetsFile();
            std::unique_ptr<juce::XmlElement> xml;
            bool migrated = false;

            if (f.existsAsFile())
                xml = juce::XmlDocument::parse (f);
            if (xml == nullptr && f.withFileExtension ("bak").existsAsFile())      // Sicherung, falls die Datei beschaedigt ist
                xml = juce::XmlDocument::parse (f.withFileExtension ("bak"));
            if (xml == nullptr)                                                      // aeltere Versionen: Presets standen in den Einstellungen
            {
                juce::PropertiesFile p (settingsOptions());
                xml = p.getXmlValue ("presets");
                migrated = xml != nullptr;
            }

            if (xml != nullptr)
                for (auto* e : xml->getChildIterator())
                    if (e->hasTagName ("Preset"))
                        list.push_back ({ juce::jlimit (0, 1, e->getIntAttribute ("bank")),
                                          juce::jlimit (0, 127, e->getIntAttribute ("led")),
                                          e->getStringAttribute ("name"),
                                          e->getStringAttribute ("device", dnafxName()) });   // aeltere Eintraege gehoeren zum DNAfx
            std::sort (list.begin(), list.end(), [] (const PresetEntry& a, const PresetEntry& b)
                       { return a.device == b.device ? a.slot() < b.slot() : a.device < b.device; });

            if (migrated)
                save();    // einmal in die neue Datei uebernehmen (der alte Eintrag in den Einstellungen bleibt als Reserve)
        }

        void save()
        {
            juce::XmlElement xml ("Presets");
            xml.setAttribute ("version", 1);
            for (const auto& e : list)
            {
                auto* c = xml.createNewChildElement ("Preset");
                c->setAttribute ("bank", e.bank);
                c->setAttribute ("led", e.led);
                c->setAttribute ("name", e.name);
                c->setAttribute ("device", e.device);
            }

            const auto f = presetsFile();
            f.getParentDirectory().createDirectory();
            if (f.existsAsFile())
                f.copyFileTo (f.withFileExtension ("bak"));       // letzten Stand als Sicherung behalten
            f.replaceWithText (xml.toString());
        }

        std::vector<PresetEntry> list;
        int changeCount = 0;
    };

    // Ein Eintrag im Fenster: Hauptflaeche (Display) mit zwei kleinen Display-Knoepfen darin
    class PresetRow : public juce::Component
    {
    public:
        PresetRow (const PresetEntry& e, std::function<void (int, int)> onSelect,
                   std::function<void (int, int)> onDuplicate, std::function<void (int, int)> onDelete)
            : entry (e), main (presetName (e.bank, e.led) + "   " + e.name, colUebers),
              dup ("Duplizieren", colMidiIn), del (de ("L\xc3\xb6schen"), colMidiOut)
        {
            main.setKeepCase (true);
            main.setTextLayout (true, 10.0f, 220.0f);
            main.onClick = [=] { onSelect (e.bank, e.led); };
            dup.onClick  = [=] { onDuplicate (e.bank, e.led); };
            del.onClick  = [=] { onDelete (e.bank, e.led); };
            addAndMakeVisible (main);
            addAndMakeVisible (dup);
            addAndMakeVisible (del);
        }

        void setMarked (bool m) { main.setMarked (m); }
        const PresetEntry entry;

        void resized() override
        {
            auto r = getLocalBounds();
            main.setBounds (r);
            auto in = r.reduced (8, 7);
            del.setBounds (in.removeFromRight (96));
            in.removeFromRight (6);
            dup.setBounds (in.removeFromRight (120));
        }

    private:
        DisplayButton main, dup, del;
    };

    class PresetsPanel : public juce::Component, private juce::Timer
    {
    public:
        // getSlot liefert das aktuell gewaehlte Preset (Bank, LED), selectSlot waehlt einen Platz im Plugin
        PresetsPanel (std::function<std::pair<int, int>()> getSlot, std::function<void (int, int)> selectSlot)
            : getCurrent (std::move (getSlot)), selectCurrent (std::move (selectSlot))
        {
            setLookAndFeel (&lnf);
            setSize (520, 440);

            title.setText ("PRESETS", juce::dontSendNotification);
            title.setFont (displayFont (22.0f));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));

            hint.setFont (displayFont (12.0f));
            hint.setColour (juce::Label::textColourId, juce::Colour (0xff9aa3b2));
            hint.setJustificationType (juce::Justification::topLeft);
            hint.setText (RoutedMidi::de ("Klick auf einen Eintrag w\xc3\xa4hlt das Preset. Namen \xc3\xa4ndern: Stift im Hauptfenster. "
                          "Neu legt einen Eintrag f\xc3\xbcr das aktuelle Preset an. Gezeigt werden nur die Presets des gew\xc3\xa4hlten Ger\xc3\xa4ts."),
                          juce::dontSendNotification);

            newButton.onClick = [this]
            {
                const auto cur = getCurrent();
                auto& s = PresetStore::get();
                const int slot = s.addNew (cur.first, cur.second);
                if (slot >= 0)
                    selectCurrent (slot / 128, slot % 128);
            };

            viewport.setViewedComponent (&listHolder, false);
            viewport.setScrollBarsShown (true, false);
            for (auto* c : std::initializer_list<juce::Component*> { &title, &hint, &newButton, &viewport })
                addAndMakeVisible (c);

            rebuild();
            startTimerHz (10);
        }

        ~PresetsPanel() override
        {
            stopTimer();
            setLookAndFeel (nullptr);
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff131a26));
            g.setColour (accent);
            g.fillRect (0, 0, getWidth(), 3);
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced (20);
            auto head = a.removeFromTop (36);
            newButton.setBounds (head.removeFromRight (110).withTrimmedTop (2).withTrimmedBottom (2));
            title.setBounds (head);
            a.removeFromTop (4);
            hint.setBounds (a.removeFromTop (34));
            a.removeFromTop (8);
            viewport.setBounds (a);
            layoutRows();
        }

    private:
        void timerCallback() override
        {
            auto& s = PresetStore::get();
            if (s.version() != seenVersion || selectedDevice() != seenDevice)
                rebuild();

            const auto cur = getCurrent();
            for (auto* r : rows)
                r->setMarked (r->entry.bank == cur.first && r->entry.led == cur.second);
        }

        void rebuild()
        {
            auto& s = PresetStore::get();
            seenVersion = s.version();
            seenDevice = selectedDevice();
            rows.clear();
            for (const auto& e : s.entries())
            {
                auto* row = new PresetRow (e,
                    [this] (int b, int l) { selectCurrent (b, l); },
                    [this] (int b, int l) { const int slot = PresetStore::get().duplicate (b, l); if (slot >= 0) selectCurrent (slot / 128, slot % 128); },
                    [this] (int b, int l) { PresetStore::get().remove (b, l); });
                rows.add (row);
                listHolder.addAndMakeVisible (row);
            }
            layoutRows();
        }

        void layoutRows()
        {
            const int w = juce::jmax (100, viewport.getWidth() - viewport.getScrollBarThickness());
            const int rowH = 48;
            int y = 0;
            for (auto* r : rows)
            {
                r->setBounds (0, y, w, rowH - 6);
                y += rowH;
            }
            listHolder.setSize (w, juce::jmax (y, 10));
        }

        CarbonLookAndFeel lnf;
        std::function<std::pair<int, int>()> getCurrent;
        std::function<void (int, int)> selectCurrent;
        juce::Label title, hint;
        DisplayButton newButton { "Neu", colTheme };
        juce::Viewport viewport;
        juce::Component listHolder;
        juce::OwnedArray<PresetRow> rows;
        int seenVersion = -1;
        juce::String seenDevice;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetsPanel)
    };

    // Fenster oeffnen; ein zweiter Klick holt das vorhandene nach vorn
    inline void openPresetsWindow (juce::Component::SafePointer<juce::DialogWindow>& window,
                                   std::function<std::pair<int, int>()> getSlot,
                                   std::function<void (int, int)> selectSlot)
    {
        if (window != nullptr)
        {
            window->toFront (true);
            return;
        }

        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (new PresetsPanel (std::move (getSlot), std::move (selectSlot)));
        o.dialogTitle = "Presets";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = true;
        window = o.launchAsync();
    }
}
