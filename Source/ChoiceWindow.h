// RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
// Auswahlfenster fuer GERAET (alle Geraete) und THEME (nur die Themes des gewaehlten Geraets).
// Geoeffnet wird es mit einem Klick auf das jeweilige Display oben links im Hauptfenster.
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "Settings.h"
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace RoutedMidi
{
    class ChoicePanel : public juce::Component
    {
    public:
        enum class Mode { device, theme };

        explicit ChoicePanel (Mode m) : mode (m)
        {
            setLookAndFeel (&lnf);

            title.setFont (displayFont (22.0f));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));
            title.setText (mode == Mode::device ? de ("GER\xc3\x84T") : "THEME", juce::dontSendNotification);

            caption.setFont (displayFont (11.0f));
            caption.setColour (juce::Label::textColourId, juce::Colour (0xffb9bfcc));
            hint.setFont (displayFont (11.0f));
            hint.setColour (juce::Label::textColourId, juce::Colour (0xff9aa3b2));

            noThemesButton.onClick = [] {};   // klickbar, loest aber nichts aus
            backButton.onClick = [this] { closeWindow(); };

            if (mode == Mode::device)
            {
                caption.setText (de ("VERF\xc3\x9cGBARE GER\xc3\x84TE"), juce::dontSendNotification);
                hint.setText ("Weitere Ger" + de ("\xc3\xa4te") + " folgen", juce::dontSendNotification);
                dnafxChoice.setSelected (selectedDevice() == dnafxName());
                dnafxChoice.onClick = [this]
                {
                    setSelectedDevice (dnafxName());
                    closeWindow();
                };
                addAndMakeVisible (dnafxChoice);
            }
            else
            {
                caption.setText ("THEMES VON " + selectedDevice().toUpperCase(), juce::dontSendNotification);
                if (selectedDevice() == dnafxName())
                {
                    hint.setText ("Weitere Themes folgen", juce::dontSendNotification);
                    carbonChoice.setSelected (selectedTheme() == carbonDnaName());
                    carbonChoice.onClick = [this]
                    {
                        setSelectedTheme (carbonDnaName());
                        closeWindow();
                    };
                    addAndMakeVisible (carbonChoice);
                }
                else
                {
                    hint.setText (de ("Keine Themes f\xc3\xbcr dieses Ger\xc3\xa4t"), juce::dontSendNotification);
                    addAndMakeVisible (noThemesButton);
                }
            }

            addAndMakeVisible (title);
            addAndMakeVisible (caption);
            addAndMakeVisible (hint);
            addAndMakeVisible (backButton);
            setSize (400, 250);
        }

        ~ChoicePanel() override { setLookAndFeel (nullptr); }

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
            a.removeFromTop (12);
            caption.setBounds (a.removeFromTop (16));
            a.removeFromTop (6);
            const auto choice = a.removeFromTop (44);
            dnafxChoice.setBounds (choice);
            carbonChoice.setBounds (choice);
            noThemesButton.setBounds (choice);
            a.removeFromTop (6);
            hint.setBounds (a.removeFromTop (16));
            backButton.setBounds (getLocalBounds().reduced (20).removeFromBottom (38).removeFromLeft (130));
        }

    private:
        void closeWindow()
        {
            if (auto* w = findParentComponentOfClass<juce::DialogWindow>())
                w->exitModalState (0);
        }

        Mode mode;
        CarbonLookAndFeel lnf;
        juce::Label title, caption, hint;
        CarbonButton dnafxChoice { "H&B DNAfx GiT Pro" };
        CarbonButton carbonChoice { "CARBON DNA" };
        DisplayButton noThemesButton { "Keine Themes vorhanden", colTheme };
        DisplayButton backButton { de ("Zur\xc3\xbc" "ck"), colMidiIn };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoicePanel)
    };

    // Fenster oeffnen; ein zweiter Klick holt das vorhandene nach vorn
    inline void openChoiceWindow (juce::Component::SafePointer<juce::DialogWindow>& window, ChoicePanel::Mode mode)
    {
        if (window != nullptr)
        {
            window->toFront (true);
            return;
        }

        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (new ChoicePanel (mode));
        o.dialogTitle = mode == ChoicePanel::Mode::device ? de ("Ger\xc3\xa4t") : "Theme";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = false;
        window = o.launchAsync();
    }
}
