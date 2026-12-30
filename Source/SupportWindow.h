// RoutedMidi v0.2.11.7 · Build 103 · 30.12.2026 · Pre-Alpha (Phase 1)
// Support-Knopf (Display) und Fenster "Support & Social Media" nach Regelwerk (Vorbild StageMate):
// kurzer Text, Links zu Instagram und TikTok (housi_666), darunter Nutzungsbedingungen und Datenschutz.
// Schliessen mit dem Kreuz oder Esc. Die Rechtstexte-Fenster folgen spaeter (siehe RoadMap.txt).
#pragma once

#include "Umlaut.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include "CarbonLookAndFeel.h"
#include "DisplayStyle.h"

namespace RoutedMidi
{
    // Knopf "Support" in der Kopfzeile oben rechts (farbiges Display)
    class SupportButton : public DisplayButton
    {
    public:
        SupportButton() : DisplayButton ("Support", colMidiOut) { setTooltip ("Support"); }
    };

    class SupportPanel : public juce::Component
    {
    public:
        SupportPanel()
        {
            setLookAndFeel (&lnf);
            setSize (440, 360);   // Knoepfe untereinander, jeder in voller Breite: auch lange Texte passen komplett

            title.setText ("SUPPORT & SOCIAL MEDIA", juce::dontSendNotification);
            title.setFont (displayFont (22.0f));
            title.setColour (juce::Label::textColourId, juce::Colour (0xffeef1f6));

            text.setText (RoutedMidi::de ("Fragen, Probleme oder Ideen zu RoutedMidi? Schreib mir \xc3\xbc" "ber einen dieser Kan\xc3\xa4le - "
                          "das ist gleichzeitig der Support-Kontakt."),
                          juce::dontSendNotification);
            text.setFont (displayFont (14.0f));
            text.setColour (juce::Label::textColourId, juce::Colour (0xffb9bfcc));
            text.setJustificationType (juce::Justification::topLeft);

            instagram.onClick = [] { juce::URL ("https://www.instagram.com/housi_666/").launchInDefaultBrowser(); };
            tiktok.onClick    = [] { juce::URL ("https://www.tiktok.com/@housi_666").launchInDefaultBrowser(); };

            // Rechtstexte folgen spaeter, bis dahin gesperrt
            terms.setEnabled (false);
            privacy.setEnabled (false);
            terms.setTooltip (RoutedMidi::de ("Folgt in einer sp\xc3\xa4teren Version"));
            privacy.setTooltip (RoutedMidi::de ("Folgt in einer sp\xc3\xa4teren Version"));

            for (auto* c : std::initializer_list<juce::Component*> { &title, &text, &instagram, &tiktok, &terms, &privacy })
                addAndMakeVisible (c);
        }

        ~SupportPanel() override { setLookAndFeel (nullptr); }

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
            text.setBounds (a.removeFromTop (66));
            a.removeFromTop (8);

            instagram.setBounds (a.removeFromTop (42));
            a.removeFromTop (10);
            tiktok.setBounds (a.removeFromTop (42));

            a.removeFromTop (20);
            terms.setBounds (a.removeFromTop (38));
            a.removeFromTop (10);
            privacy.setBounds (a.removeFromTop (38));
        }

    private:
        CarbonLookAndFeel lnf;
        juce::Label title, text;
        DisplayButton instagram { "Instagram: housi_666", colMidiOut };
        DisplayButton tiktok    { "TikTok: housi_666", colUebers };
        DisplayButton terms     { "Nutzungsbedingungen", colHost };
        DisplayButton privacy   { "Datenschutz", colHost };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SupportPanel)
    };

    // Fenster oeffnen; ein zweiter Klick holt das vorhandene nach vorn
    inline void openSupportWindow (juce::Component::SafePointer<juce::DialogWindow>& window)
    {
        if (window != nullptr)
        {
            window->toFront (true);
            return;
        }

        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (new SupportPanel());
        o.dialogTitle = "Support & Social Media";
        o.dialogBackgroundColour = juce::Colour (0xff131a26);
        o.escapeKeyTriggersCloseButton = true;
        o.useNativeTitleBar = true;
        o.resizable = false;
        window = o.launchAsync();
    }
}
