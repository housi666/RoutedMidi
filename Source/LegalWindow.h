// RoutedMidi v0.2.11.10 · Build 106 · 30.12.2026 · Pre-Alpha (Phase 1)
// Fenster "Rechtstexte" mit den Reitern Nutzungsbedingungen, Datenschutz und Lizenzen (Vorbild Drummed).
// Der Inhalt steht in Rechtstexte.txt (Projektordner, UTF-8) und wird beim Build eingebettet.
// Schliessen mit dem Kreuz oder Esc.
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include "BinaryData.h"
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace RoutedMidi
{
    // Reiter, mit denen das Fenster starten kann (Reihenfolge wie in Rechtstexte.txt, dritter Reiter: Lizenzen)
    enum class LegalTab { terms = 0, privacy = 1 };

    struct LegalLine    { juce::String text; bool heading; };
    struct LegalSection { juce::String title; std::vector<LegalLine> lines; };

    // Erste Zeile = Kopfzeile (wird uebersprungen), "//" = Kommentar, "# " = Reiter, "## " = Abschnitt, sonst Absatz
    inline std::vector<LegalSection> parseLegalTexts()
    {
        std::vector<LegalSection> out;
        auto lines = juce::StringArray::fromLines (juce::String::fromUTF8 (BinaryData::Rechtstexte_txt, BinaryData::Rechtstexte_txtSize));
        lines.remove (0);

        for (const auto& raw : lines)
        {
            const auto line = raw.trim();
            if (line.isEmpty() || line.startsWith ("//"))
                continue;

            if (line.startsWith ("# "))
                out.push_back ({ line.substring (2).trim(), {} });
            else if (! out.empty())
            {
                const bool heading = line.startsWith ("## ");
                out.back().lines.push_back ({ heading ? line.substring (3).trim() : line, heading });
            }
        }
        return out;
    }

    class LegalPanel : public juce::Component
    {
    public:
        explicit LegalPanel (LegalTab startTab) : sections (parseLegalTexts())
        {
            setLookAndFeel (&lnf);

            title.setText ("RECHTSTEXTE", juce::dontSendNotification);
            title.setFont (displayFont (22.0f));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));
            addAndMakeVisible (title);

            text.setMultiLine (true, true);
            text.setReadOnly (true);
            text.setCaretVisible (false);
            text.setScrollbarsShown (true);
            text.setIndents (12, 10);
            text.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0b0e18));
            text.setColour (juce::TextEditor::outlineColourId, juce::Colour (0x20ffffff));
            text.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0x20ffffff));
            addAndMakeVisible (text);

            for (int i = 0; i < (int) sections.size(); ++i)
            {
                auto* b = tabs.add (new DisplayButton (sections[(size_t) i].title, colHost));
                b->onClick = [this, i] { showTab (i); };
                addAndMakeVisible (b);
            }

            setSize (640, 560);
            showTab ((int) startTab);
        }

        ~LegalPanel() override { setLookAndFeel (nullptr); }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff131a26));
            g.setColour (accent);
            g.fillRect (0, 0, getWidth(), 3);
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced (20);
            title.setBounds (a.removeFromTop (32));
            a.removeFromTop (8);

            // Reiter: Breite nach Textlaenge, damit "Nutzungsbedingungen" ganz lesbar bleibt
            auto row = a.removeFromTop (38);
            int letters = 0;
            for (auto* b : tabs)
                letters += b->getButtonText().length() + 4;
            const int space = row.getWidth() - 8 * (tabs.size() - 1);
            for (auto* b : tabs)
            {
                b->setBounds (row.removeFromLeft (space * (b->getButtonText().length() + 4) / juce::jmax (1, letters)));
                row.removeFromLeft (8);
            }

            a.removeFromTop (12);
            text.setBounds (a);
        }

    private:
        void showTab (int index)
        {
            if (! juce::isPositiveAndBelow (index, (int) sections.size()))
                return;

            for (int i = 0; i < tabs.size(); ++i)
                tabs[i]->setMarked (i == index);

            text.clear();
            bool first = true;
            for (const auto& line : sections[(size_t) index].lines)
            {
                text.setFont (interFont (line.heading ? 15.0f : 14.0f, line.heading));
                text.setColour (juce::TextEditor::textColourId, juce::Colour (line.heading ? 0xffeef1f6 : 0xffc9ced8));
                text.moveCaretToEnd();
                text.insertTextAtCaret ((first ? "" : "\n") + line.text + (line.heading ? "" : "\n"));
                first = false;
            }
            text.moveCaretToTop (false);
        }

        CarbonLookAndFeel lnf;
        juce::Label title;
        juce::TextEditor text;
        juce::OwnedArray<DisplayButton> tabs;
        std::vector<LegalSection> sections;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LegalPanel)
    };

    // Fenster mit dem gewuenschten Reiter oeffnen
    inline void openLegalWindow (LegalTab startTab)
    {
        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (new LegalPanel (startTab));
        o.dialogTitle = "Rechtstexte";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = true;
        o.launchAsync();   // liegt vor dem Support-Fenster, das bis zum Schliessen gesperrt ist
    }
}
